/**
 * =========================================================================================
 * ĐỒ ÁN: THIẾT KẾ VÀ CHẾ TẠO HỆ THỐNG ĐIỂM DANH SINH VIÊN BẰNG VÂN TAY,
 *        TÍCH HỢP LƯU TRỮ NGOẠI TUYẾN VÀ ĐỒNG BỘ DỮ LIỆU TRỰC TUYẾN
 * Vi điều khiển: ESP32 DOIT DEVKIT V1 (30 chân)
 * Cảm biến: AS608 (UART2: GPIO16 RX, GPIO17 TX)
 * Hiển thị: LCD 1602 I2C (PCF8574: GPIO21 SDA, GPIO22 SCL)
 * Thời gian thực: RTC DS3231 (I2C: GPIO21 SDA, GPIO22 SCL)
 * Lưu trữ ngoại tuyến: Module MicroSD SPI (GPIO18 SCK, GPIO19 MISO, GPIO23 MOSI, GPIO5 CS)
 * Báo hiệu: LED Xanh (GPIO25), LED Đỏ (GPIO26), Còi Buzzer (GPIO27)
 * Nút nhấn: Enroll (GPIO34), Delete (GPIO35), Sync (GPIO32)
 * Đồng bộ đám mây: Google Sheets qua HTTPS Google Apps Script API
 * =========================================================================================
 */

#include <WiFi.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>
#include <Adafruit_Fingerprint.h>
#include <SPI.h>
#include <SD.h>
#include <FS.h>
#include <ArduinoJson.h>

#include "config.h"
WebServer server(80);
Preferences prefs;
#include "students_db.h"

// ==========================================
// KHAI BÁO CÁC ĐỐI TƯỢNG NGOẠI VI
// ==========================================
// 1. Màn hình LCD 1602 I2C
LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);

// 2. Đồng hồ thời gian thực RTC DS3231
RTC_DS3231 rtc;

// 3. Cảm biến vân tay AS608 trên HardwareSerial 2
HardwareSerial fingerSerial(2);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&fingerSerial);

// Biến trạng thái hệ thống
bool isSdCardReady = false;
bool isRtcReady = false;
bool isFingerprintReady = false;
bool isWifiConnected = false;

unsigned long lastLcdUpdateMillis = 0;
unsigned long lastAutoSyncMillis = 0;
unsigned long lastWifiCheckMillis = 0;

// ==========================================
// HÀM TIỆN ÍCH: ĐIỀU KHIỂN CÒI & LED
// ==========================================
void beepSuccess() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(120);
  digitalWrite(BUZZER_PIN, LOW);
}

void beepWarning() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(400);
  digitalWrite(BUZZER_PIN, LOW);
}

void beepError() {
  for (int i = 0; i < 2; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(150);
    digitalWrite(BUZZER_PIN, LOW);
    delay(100);
  }
}

void beepUnregistered() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(150);
    digitalWrite(BUZZER_PIN, LOW);
    delay(100);
  }
}

void beepShort() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(80);
  digitalWrite(BUZZER_PIN, LOW);
}

// ==========================================
// HÀM TIỆN ÍCH: ĐỌC THỜI GIAN THỰC TỪ DS3231
// ==========================================
String getCurrentTimeString() {
  if (isRtcReady) {
    DateTime now = rtc.now();
    char buffer[25];
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d",
             now.year(), now.month(), now.day(),
             now.hour(), now.minute(), now.second());
    return String(buffer);
  } else {
    return "2026-11-20 00:00:00";
  }
}

String getCurrentTimeShort() {
  if (isRtcReady) {
    DateTime now = rtc.now();
    char buffer[10];
    snprintf(buffer, sizeof(buffer), "%02d:%02d:%02d", now.hour(), now.minute(), now.second());
    return String(buffer);
  } else {
    return "00:00:00";
  }
}

String getCurrentDateShort() {
  if (isRtcReady) {
    DateTime now = rtc.now();
    char buffer[12];
    snprintf(buffer, sizeof(buffer), "%02d/%02d/%02d", now.day(), now.month(), now.year() % 100);
    return String(buffer);
  } else {
    return "01/01/26";
  }
}

// Xác định trạng thái điểm danh: Đúng giờ hay Đi trễ
String calculateAttendanceStatus() {
  if (!isRtcReady) return "Dung gio";
  DateTime now = rtc.now();
  
  // So sánh với mốc CLASS_START_HOUR:CLASS_START_MINUTE + LATE_THRESHOLD_MIN
  int currentTotalMinutes = now.hour() * 60 + now.minute();
  int lateThresholdMinutes = CLASS_START_HOUR * 60 + CLASS_START_MINUTE + LATE_THRESHOLD_MIN;

  if (currentTotalMinutes > lateThresholdMinutes) {
    return "Di tre";
  } else {
    return "Dung gio";
  }
}

// ==========================================
// QUẢN LÝ THẺ NHỚ MICROSD (LƯU TRỮ NGOẠI TUYẾN)
// ==========================================
void initSdCard() {
  Serial.print(F("[SD] Khoi tao the nho MicroSD tren VSPI... "));
  SPI.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
  
  if (!SD.begin(SD_CS_PIN, SPI)) {
    Serial.println(F("THAT BAI! Khong tim thay the nho hoặc chan CS loi."));
    isSdCardReady = false;
  } else {
    Serial.println(F("THANH CONG!"));
    isSdCardReady = true;

    // Kiểm tra và tạo header file lịch sử nếu chưa có
    if (!SD.exists(FILE_ATTENDANCE_HISTORY)) {
      File f = SD.open(FILE_ATTENDANCE_HISTORY, FILE_WRITE);
      if (f) {
        f.println("Finger_ID,MSSV,Name,Class,Timestamp,Status,Sync_Mode");
        f.close();
      }
    }
  }
}

bool appendAttendanceToSd(uint16_t fingerId, const char* mssv, const char* name, const char* className, const char* timestamp, const char* status, const char* syncMode) {
  if (!isSdCardReady) {
    initSdCard();
    if (!isSdCardReady) return false;
  }

  File f = SD.open(FILE_ATTENDANCE_HISTORY, FILE_APPEND);
  if (!f) {
    Serial.println(F("[SD] Loi khong the mo file lich su!"));
    return false;
  }

  f.printf("%d,%s,%s,%s,%s,%s,%s\n", fingerId, mssv, name, className, timestamp, status, syncMode);
  f.close();
  Serial.println(F("[SD] Da luu ban ghi vao the nho thanh cong."));
  return true;
}

bool queueUnsyncedRecord(uint16_t fingerId, const char* mssv, const char* name, const char* className, const char* timestamp, const char* status) {
  if (!isSdCardReady) {
    initSdCard();
    if (!isSdCardReady) return false;
  }

  File f = SD.open(FILE_UNSYNCED_QUEUE, FILE_APPEND);
  if (!f) {
    Serial.println(F("[SD] Loi khong the mo file hang doi chua dong bo!"));
    return false;
  }

  f.printf("%d,%s,%s,%s,%s,%s\n", fingerId, mssv, name, className, timestamp, status);
  f.close();
  Serial.println(F("[SD] Da dua vao hang doi OFFLINE cho dong bo!"));
  return true;
}

// ==========================================
// GỬI DỮ LIỆU ĐIỂM DANH LÊN GOOGLE SHEETS
// ==========================================
bool sendAttendanceToGoogleSheets(uint16_t fingerId, const char* mssv, const char* name, const char* className, const char* timestamp, const char* status, const char* syncMode) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("[CLOUD] Wi-Fi chua ket noi, khong the gui truc tuyen!"));
    return false;
  }

  Serial.println(F("[CLOUD] Dang ket noi Google Apps Script qua HTTPS..."));
  
  WiFiClientSecure client;
  client.setInsecure(); // Bo qua xac thuc SSL CA de ket noi Google de dang
  client.setTimeout(12000);

  HTTPClient http;
  if (!http.begin(client, GOOGLE_SCRIPT_URL)) {
    Serial.println(F("[CLOUD] Loi begin HTTPClient!"));
    return false;
  }

  http.addHeader("Content-Type", "application/json");
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS); // Không follow 302 bằng POST vì script.googleusercontent.com chỉ nhận GET (trả 400)

  // Đóng gói JSON
  StaticJsonDocument<300> doc;
  doc["finger_id"]   = fingerId;
  doc["mssv"]        = mssv;
  doc["name"]        = name;
  doc["class_name"]  = className;
  doc["timestamp"]   = timestamp;
  doc["status"]      = status;
  doc["sync_mode"]   = syncMode;

  String jsonString;
  serializeJson(doc, jsonString);

  int httpCode = http.POST(jsonString);
  bool success = false;

  if (httpCode > 0) {
    Serial.printf("[CLOUD] Ma phan hoi HTTP: %d\n", httpCode);
    if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_FOUND || httpCode == 200 || httpCode == 302) {
      String response = http.getString();
      Serial.printf("[CLOUD] Google Sheets phan hoi: %s\n", response.c_str());
      success = true;
    }
  } else {
    Serial.printf("[CLOUD] Loi HTTP POST: %s\n", http.errorToString(httpCode).c_str());
  }

  http.end();
  return success;
}

// ==========================================
// ĐỒNG BỘ DỮ LIỆU NGOẠI TUYẾN KHI CÓ MẠNG
// ==========================================
void syncOfflineQueue() {
  if (WiFi.status() != WL_CONNECTED || !isSdCardReady) return;

  if (!SD.exists(FILE_UNSYNCED_QUEUE)) return;

  File queueFile = SD.open(FILE_UNSYNCED_QUEUE, FILE_READ);
  if (!queueFile || queueFile.size() == 0) {
    if (queueFile) queueFile.close();
    return;
  }

  Serial.println(F("\n[SYNC] Bat dau dong bo du lieu ngoai tuyen len Google Sheets..."));
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Dang dong bo...");
  lcd.setCursor(0, 1);
  lcd.print("Vui long cho!");

  File tempFile = SD.open(FILE_TEMP_QUEUE, FILE_WRITE);
  int successCount = 0;
  int failCount = 0;

  while (queueFile.available()) {
    String line = queueFile.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) continue;

    // Parse CSV line: fingerId, mssv, name, className, timestamp, status
    int idx1 = line.indexOf(',');
    int idx2 = line.indexOf(',', idx1 + 1);
    int idx3 = line.indexOf(',', idx2 + 1);
    int idx4 = line.indexOf(',', idx3 + 1);
    int idx5 = line.indexOf(',', idx4 + 1);

    if (idx1 == -1 || idx2 == -1 || idx3 == -1 || idx4 == -1 || idx5 == -1) {
      continue; // Dòng sai định dạng
    }

    uint16_t fid = line.substring(0, idx1).toInt();
    String mssv = line.substring(idx1 + 1, idx2);
    String name = line.substring(idx2 + 1, idx3);
    String className = line.substring(idx3 + 1, idx4);
    String timestamp = line.substring(idx4 + 1, idx5);
    String status = line.substring(idx5 + 1);

    // Gửi lên Google Sheets với sync_mode = "Sync from SD"
    bool sent = sendAttendanceToGoogleSheets(fid, mssv.c_str(), name.c_str(), className.c_str(), timestamp.c_str(), status.c_str(), "Sync from SD");
    
    if (sent) {
      successCount++;
      delay(200); // Tránh rate-limit của Google Script
    } else {
      failCount++;
      // Nếu gửi thất bại, giữ lại dòng này trong file tạm
      if (tempFile) {
        tempFile.println(line);
      }
    }
  }

  queueFile.close();
  if (tempFile) tempFile.close();

  // Thay thế file hàng đợi bằng các bản ghi còn sót lại (nếu có lỗi)
  SD.remove(FILE_UNSYNCED_QUEUE);
  if (failCount > 0) {
    SD.rename(FILE_TEMP_QUEUE, FILE_UNSYNCED_QUEUE);
    Serial.printf("[SYNC] Hoan tat: Thanh cong %d, That bai %d (se thu lai sau)\n", successCount, failCount);
    if (successCount > 0) beepWarning(); // 1 tiếng dài khi đồng bộ lên Sheet thành công
  } else {
    SD.remove(FILE_TEMP_QUEUE);
    Serial.printf("[SYNC] Dong bo TOAN BO %d ban ghi thanh cong!\n", successCount);
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Dong bo xong!");
  lcd.setCursor(0, 1);
  lcd.printf("OK: %d | Loi: %d", successCount, failCount);
  digitalWrite(LED_GREEN_PIN, HIGH); // Bật sáng LED Xanh suốt quá trình xác nhận điểm danh
  beepSuccess();
  delay(2000);
  digitalWrite(LED_GREEN_PIN, LOW); // Tắt LED Xanh khi kết thúc hiển thị
}

// ==========================================
// CHẾ ĐỘ ĐĂNG KÝ VÂN TAY MỚI (ENROLL MODE)
// ==========================================
uint16_t findFirstFreeFingerId() {
  for (uint16_t id = 1; id <= 127; id++) {
    if (finger.loadModel(id) != FINGERPRINT_OK) {
      return id; // ID này còn trống
    }
  }
  return 0; // Đã đầy bộ nhớ 127 vân tay
}

void enterEnrollMode() {
  beepShort();
  Serial.println(F("\n--- [ENROLL] VAO CHE DO DANG KY VAN TAY ---"));

  uint16_t freeId = findFirstFreeFingerId();
  if (freeId == 0) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Bo nho da day!");
    lcd.setCursor(0, 1);
    lcd.print("Toi da 127 SV");
    beepError();
    delay(2500);
    return;
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("DANG KY ID: ");
  lcd.print(freeId);
  lcd.setCursor(0, 1);
  lcd.print("Dat tay vao L1...");

  // BƯỚC 1: Lấy mẫu lần 1
  int p = -1;
  unsigned long startEnrollTime = millis();
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    if (millis() - startEnrollTime > 15000) { // Hết hạn 15s
      lcd.clear();
      lcd.print("Het thoi gian!");
      beepWarning();
      delay(2000);
      return;
    }
    delay(50);
  }

  p = finger.image2Tz(1);
  if (p != FINGERPRINT_OK) {
    lcd.clear();
    lcd.print("Loi hinh anh L1!");
    beepError();
    delay(2000);
    return;
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Lay L1 THANH CONG");
  lcd.setCursor(0, 1);
  lcd.print("Nac ngon tay ra!");
  beepShort();
  delay(1500);

  // Chờ người dùng nhấc tay ra
  p = 0;
  while (p != FINGERPRINT_NOFINGER) {
    p = finger.getImage();
    delay(50);
  }

  // BƯỚC 2: Lấy mẫu lần 2 để kiểm chứng
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Dat lai ngon tay");
  lcd.setCursor(0, 1);
  lcd.print("Xac nhan L2...");

  p = -1;
  startEnrollTime = millis();
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    if (millis() - startEnrollTime > 15000) {
      lcd.clear();
      lcd.print("Het thoi gian!");
      beepWarning();
      delay(2000);
      return;
    }
    delay(50);
  }

  p = finger.image2Tz(2);
  if (p != FINGERPRINT_OK) {
    lcd.clear();
    lcd.print("Loi hinh anh L2!");
    beepError();
    delay(2000);
    return;
  }

  // BƯỚC 3: Tạo Model ghép 2 lần lấy mẫu
  p = finger.createModel();
  if (p != FINGERPRINT_OK) {
    lcd.clear();
    lcd.print("Van tay k khop!");
    lcd.setCursor(0, 1);
    lcd.print("Vui long lam lai");
    beepError();
    delay(2500);
    return;
  }

  // BƯỚC 4: Lưu vào bộ nhớ Flash của cảm biến AS608
  p = finger.storeModel(freeId);
  if (p == FINGERPRINT_OK) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("DANG KY OK!");
    lcd.setCursor(0, 1);
    lcd.printf("Luu vao ID: %d", freeId);
    digitalWrite(LED_GREEN_PIN, HIGH); // Bật sáng LED Xanh suốt quá trình xác nhận điểm danh
  beepSuccess();
    Serial.printf("[ENROLL] Luu van tay thanh cong vao ID #%d\n", freeId);
    delay(2500);
  } else {
    lcd.clear();
    lcd.print("Loi luu Flash!");
    beepError();
    delay(2000);
  }
}

// ==========================================
// CHẾ ĐỘ XÓA VÂN TAY (DELETE MODE)
// ==========================================
void enterDeleteMode() {
  beepShort(); // 1 tiếng khi bấm BT3
  while (digitalRead(BTN_DELETE_PIN) == LOW) delay(20); // Chờ nhả nút BT3

  uint16_t idToDelete = 1;
  auto updateDeleteLcd = [&]() {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.printf("XOA VAN TAY ID:%d", idToDelete);
    lcd.setCursor(0, 1);
    lcd.print("BT3:Doi  BT2:Xoa");
  };
  updateDeleteLcd();

  unsigned long startTime = millis();
  while (millis() - startTime < 6000) {
    if (digitalRead(BTN_DELETE_PIN) == LOW) {
      beepShort(); // 1 tiếng khi bấm BT3 đổi ID
      idToDelete++;
      if (idToDelete > 127) idToDelete = 1;
      updateDeleteLcd();
      startTime = millis(); // Gia hạn thời gian chờ
      while (digitalRead(BTN_DELETE_PIN) == LOW) delay(20);
      delay(150);
    }
    if (digitalRead(BTN_SYNC_PIN) == LOW) {
      beepShort(); // 1 tiếng khi bấm BT2 xác nhận
      if (finger.deleteModel(idToDelete) == FINGERPRINT_OK) {
        lcd.clear();
        lcd.printf("Da xoa ID: %d", idToDelete);
        digitalWrite(LED_GREEN_PIN, HIGH);
        beepSuccess();
        digitalWrite(LED_GREEN_PIN, LOW);
      } else {
        lcd.clear();
        lcd.print("Loi xoa ID!");
        beepError();
      }
      delay(2000);
      return;
    }
    delay(50);
  }
  lcd.clear();
  lcd.print("Huy thao tac xoa");
  delay(1000);
}

// ==========================================
// XỬ LÝ QUÉT VÂN TAY VÀ ĐIỂM DANH
// ==========================================
void processFingerprintScanning() {
  uint8_t p = finger.getImage();
  if (p != FINGERPRINT_OK) return; // Không có ngón tay chạm vào

  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Hinh anh mo!");
    lcd.setCursor(0, 1);
    lcd.print("Thu lai");
    beepWarning();
    delay(1200);
    return;
  }

  p = finger.fingerFastSearch();
  if (p != FINGERPRINT_OK) {
    // Không tìm thấy vân tay trong CSDL của AS608
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Khong hop le!");
    lcd.setCursor(0, 1);
    lcd.print("Chua dang ky");
    beepError();
    Serial.println(F("[FINGER] Van tay khong khop trong CSDL!"));
    delay(2000);
    return;
  }

  // TÌM THẤY VÂN TAY HỢP LỆ!
  uint16_t matchedId = finger.fingerID;
  uint16_t confidence = finger.confidence;
  Serial.printf("\n[FINGER] Tim thay ID #%d | Do tin cay: %d\n", matchedId, confidence);

  // Tra cứu thông tin sinh viên từ Cơ sở dữ liệu
  StudentInfo* student = getStudentById(matchedId);
  char mssvStr[15];
  char nameStr[35];
  char classStr[15];

  if (student != nullptr) {
    strncpy(mssvStr, student->mssv, sizeof(mssvStr));
    strncpy(nameStr, student->fullName, sizeof(nameStr));
    strncpy(classStr, student->className, sizeof(classStr));

    // ==========================================
    // KIỂM TRA CƠ CHẾ CHỐNG ĐIỂM DANH TRÙNG LẶP
    // ==========================================
    if (isDuplicateAttendance(student, ANTI_DUPLICATE_INTERVAL_MS)) {
      Serial.printf("[DUPLICATE] Sinh vien %s vua diem danh, tu choi quet lai!\n", nameStr);
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print(nameStr);
      lcd.setCursor(0, 1);
      lcd.print("Da diem danh roi!");
      beepWarning();
      delay(2500);
      return;
    }
    // Cập nhật mốc thời gian điểm danh mới nhất
    updateStudentAttendanceTime(student);
  } else {
    // Trường hợp ID có trên cảm biến nhưng chưa khai báo trong students_db.h -> đọc từ Preferences (Web)
    prefs.begin("students", true);
    String pMssv = prefs.getString(("m" + String(matchedId)).c_str(), "");
    String pName = prefs.getString(("n" + String(matchedId)).c_str(), "");
    String pCls  = prefs.getString(("c" + String(matchedId)).c_str(), "");
    prefs.end();
    if (pMssv.length() > 0) strncpy(mssvStr, pMssv.c_str(), sizeof(mssvStr));
    else snprintf(mssvStr, sizeof(mssvStr), "SV_%03d", matchedId);
    if (pName.length() > 0) strncpy(nameStr, pName.c_str(), sizeof(nameStr));
    else snprintf(nameStr, sizeof(nameStr), "Sinh Vien %d", matchedId);
    if (pCls.length() > 0) strncpy(classStr, pCls.c_str(), sizeof(classStr));
    else strncpy(classStr, "-", sizeof(classStr));
  }

  // Lấy thời gian từ RTC DS3231
  String timestampStr = getCurrentTimeString();
  String statusStr = calculateAttendanceStatus();

  // Hiển thị kết quả lên màn hình LCD 1602
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(nameStr);
  lcd.setCursor(0, 1);
  lcd.printf("%s", mssvStr);
  digitalWrite(LED_GREEN_PIN, HIGH); // Bật sáng LED Xanh suốt quá trình xác nhận điểm danh
  beepSuccess();

  // LƯU LỊCH SỬ VÀO THẺ NHỚ MICROSD (BẢO TOÀN DỮ LIỆU)
  appendAttendanceToSd(matchedId, mssvStr, nameStr, classStr, timestampStr.c_str(), statusStr.c_str(), 
                       (WiFi.status() == WL_CONNECTED) ? "Direct WiFi" : "Saved SD Offline");

  // GỬI LÊN CLOUD GOOGLE SHEETS
  bool cloudSent = false;
  if (WiFi.status() == WL_CONNECTED) {
    cloudSent = sendAttendanceToGoogleSheets(matchedId, mssvStr, nameStr, classStr, timestampStr.c_str(), statusStr.c_str(), "Direct WiFi");
  }

  if (cloudSent) {
    Serial.println(F("[PROCESS] Diem danh thanh cong -> Da gui Google Sheets!"));
    lcd.setCursor(12, 1);
    lcd.print("[OK]");
    beepWarning(); // 1 tiếng dài khi đồng bộ lên Sheet thành công
  } else {
    Serial.println(F("[PROCESS] Khong the gui Cloud ngay bay gio -> Dua vao hang doi Offline"));
    queueUnsyncedRecord(matchedId, mssvStr, nameStr, classStr, timestampStr.c_str(), statusStr.c_str());
    lcd.setCursor(12, 1);
    lcd.print("[SD]");
  }

  delay(2000);
  digitalWrite(LED_GREEN_PIN, LOW); // Tắt LED Xanh khi kết thúc hiển thị
}

// ==========================================
// CẬP NHẬT MÀN HÌNH CHỜ (IDLE DISPLAY)
// ==========================================
void updateIdleDisplay() {
  if (millis() - lastLcdUpdateMillis < 1000) return;
  lastLcdUpdateMillis = millis();

  lcd.setCursor(0, 0);
  lcd.print(getCurrentDateShort());
  lcd.print(" ");
  lcd.print(getCurrentTimeShort());
  lcd.print(" ");
  
  if (WiFi.status() == WL_CONNECTED) {
    lcd.print("WF:OK");
  } else {
    lcd.print("WF:-- ");
  }

  lcd.setCursor(0, 1);
  lcd.print("Dat tay diem danh");
}

void setupWebServer() {
  server.on("/", HTTP_GET, []() {
    String html = "<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>";
    html += "<title>Diem Danh Van Tay ESP32</title>";
    html += "<style>body{font-family:sans-serif;max-width:480px;margin:20px auto;padding:15px;background:#f5f5f5;}";
    html += ".card{background:#fff;padding:15px;border-radius:10px;margin-bottom:15px;box-shadow:0 2px 5px rgba(0,0,0,0.1);}";
    html += "input,button{width:100%;padding:10px;margin:6px 0;box-sizing:border-box;border-radius:6px;border:1px solid #ccc;}";
    html += "button{background:#1976d2;color:#fff;border:none;font-weight:bold;cursor:pointer;}";
    html += "button.del{background:#d32f2f;} button.sync{background:#2e7d32;}</style></head><body>";
    html += "<h2>He Thong Diem Danh ESP32</h2>";
    html += "<div class='card'><b>Trang thai:</b><br>";
    html += "WiFi: " + String(WiFi.status() == WL_CONNECTED ? "Da ket noi (" + WiFi.localIP().toString() + ")" : "Offline") + "<br>";
    html += "SD Card: " + String(isSdCardReady ? "OK" : "Loi") + " | RTC: " + String(isRtcReady ? "OK" : "Loi") + "</div>";
    html += "<div class='card'><h3>Dang ky van tay moi</h3>";
    html += "<input id='eid' type='number' min='1' max='127' placeholder='Nhap ID (1 - 127)'>";
    html += "<input id='emssv' type='text' placeholder='Nhap MSSV (VD: 20110002)'>";
    html += "<input id='ename' type='text' placeholder='Nhap Ho va Ten'>";
    html += "<input id='ecls' type='text' placeholder='Nhap Lop hoc (VD: DTVT-K18)'>";
    html += "<button onclick=\"fetch('/enroll?id='+document.getElementById('eid').value+'&mssv='+encodeURIComponent(document.getElementById('emssv').value)+'&name='+encodeURIComponent(document.getElementById('ename').value)+'&cls='+encodeURIComponent(document.getElementById('ecls').value)).then(r=>r.text()).then(t=>{alert(t);location.reload();})\">Dang ky ngay</button></div>";
    html += "<div class='card'><h3>Xoa van tay</h3>";
    html += "<input id='did' type='number' min='1' max='127' placeholder='Nhap ID can xoa'>";
    html += "<button class='del' onclick=\"fetch('/delete?id='+document.getElementById('did').value).then(r=>r.text()).then(t=>alert(t))\">Xoa ID</button></div>";
    html += "<div class='card'><button class='sync' onclick=\"fetch('/sync').then(r=>r.text()).then(t=>alert(t))\">Dong bo Google Sheets</button>";
    html += "<button class='del' onclick=\"if(confirm('Xoa SACH van tay va thong tin?'))fetch('/clearall').then(r=>r.text()).then(t=>{alert(t);location.reload();})\">Xoa TAT CA van tay &amp; thong tin</button></div>";
    html += "<div class='card'><h3>Danh sach da dang ky</h3><table style='width:100%;border-collapse:collapse;font-size:14px;'><tr style='background:#eee;text-align:left;'><th>ID</th><th>MSSV</th><th>Ho Ten</th><th>Lop</th></tr>";
    prefs.begin("students", true);
    for (int i = 1; i <= 127; i++) {
      String n = prefs.getString(("n" + String(i)).c_str(), "");
      if (n.length() > 0) {
        String m = prefs.getString(("m" + String(i)).c_str(), "-");
        String c = prefs.getString(("c" + String(i)).c_str(), "-");
        html += "<tr><td style='border-top:1px solid #ddd;padding:6px;'>" + String(i) + "</td><td style='border-top:1px solid #ddd;padding:6px;'>" + m + "</td><td style='border-top:1px solid #ddd;padding:6px;'>" + n + "</td><td style='border-top:1px solid #ddd;padding:6px;'>" + c + "</td></tr>";
      }
    }
    prefs.end();
    html += "</table></div></body></html>";
    server.send(200, "text/html", html);
  });

  server.on("/enroll", HTTP_GET, []() {
    if (!server.hasArg("id")) { server.send(400, "text/plain", "Thieu tham so id"); return; }
    int id = server.arg("id").toInt();
    if (id < 1 || id > 127) { server.send(400, "text/plain", "ID phai tu 1 den 127"); return; }
    prefs.begin("students", false);
    if (server.hasArg("mssv") && server.arg("mssv").length() > 0) prefs.putString(("m" + String(id)).c_str(), server.arg("mssv"));
    if (server.hasArg("name") && server.arg("name").length() > 0) prefs.putString(("n" + String(id)).c_str(), server.arg("name"));
    if (server.hasArg("cls")  && server.arg("cls").length()  > 0) prefs.putString(("c" + String(id)).c_str(), server.arg("cls"));
    prefs.end();
    server.send(200, "text/plain", "Da luu thong tin! Hay dat ngon tay len cam bien de dang ky.");
    enterEnrollMode();
    lcd.clear();
  });

  server.on("/delete", HTTP_GET, []() {
    if (!server.hasArg("id")) { server.send(400, "text/plain", "Thieu tham so id"); return; }
    int id = server.arg("id").toInt();
    uint8_t p = finger.deleteModel(id);
    if (p == FINGERPRINT_OK) server.send(200, "text/plain", "Da xoa thanh cong ID " + String(id));
    else server.send(500, "text/plain", "Loi xoa ID " + String(id));
  });

  server.on("/clearall", HTTP_GET, []() {
    prefs.begin("students", false);
    prefs.clear();
    prefs.end();
    if (finger.emptyDatabase() == FINGERPRINT_OK) server.send(200, "text/plain", "Da xoa SACH toan bo van tay va thong tin!");
    else server.send(500, "text/plain", "Da xoa thong tin, loi xoa bo nho cam bien!");
  });

  server.begin();
  Serial.println(F("[WEB] WebServer da khoi dong tai port 80"));
}

// ==========================================
// KHỞI ĐỘNG HỆ THỐNG (SETUP)
// ==========================================
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println(F("\n======================================================="));
  Serial.println(F("HE THONG DIEM DANH SINH VIEN BANG VAN TAY - ESP32 V1.0"));
  Serial.println(F("======================================================="));

  // Cấu hình chân IO
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_YELLOW_PIN, OUTPUT);
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(LED_RED_PIN, HIGH);    // Đèn báo nguồn luôn sáng
  digitalWrite(LED_GREEN_PIN, LOW);
  digitalWrite(LED_YELLOW_PIN, LOW);
  beepShort(); // 1 tiếng còi khi khởi động
  digitalWrite(BUZZER_PIN, LOW);

  pinMode(BTN_ENROLL_PIN, INPUT);        // Cần trở kéo ngoài 10k lên 3.3V
  pinMode(BTN_DELETE_PIN, INPUT);        // Cần trở kéo ngoài 10k lên 3.3V
  pinMode(BTN_SYNC_PIN, INPUT_PULLUP);   // Sử dụng pullup nội

  // Khởi động I2C Bus & LCD 1602
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("HE THONG DIEM DANH");
  lcd.setCursor(0, 1);
  lcd.print("Khoi dong...");
  beepShort();

  // Khởi động RTC DS3231
  Serial.print(F("[RTC] Khoi tao DS3231... "));
  if (!rtc.begin()) {
    Serial.println(F("THAT BAI! Khong tim thay RTC"));
    isRtcReady = false;
  } else {
    Serial.println(F("THANH CONG!"));
    isRtcReady = true;
    if (rtc.lostPower()) {
      Serial.println(F("[RTC] DS3231 mat nguon, dat gio mac dinh"));
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
  }

  // Khởi tạo thẻ nhớ MicroSD
  initSdCard();

  // Khởi tạo cảm biến vân tay AS608
  Serial.print(F("[AS608] Ket noi cam bien van tay... "));
  finger.begin(FINGERPRINT_BAUD);
  fingerSerial.begin(FINGERPRINT_BAUD, SERIAL_8N1, FINGERPRINT_RX_PIN, FINGERPRINT_TX_PIN);
  
  if (finger.verifyPassword()) {
    Serial.println(F("THANH CONG!"));
    isFingerprintReady = true;
    finger.getTemplateCount();
    Serial.printf("[AS608] So luong van tay hien co trong bo nho: %d\n", finger.templateCount);
  } else {
    Serial.println(F("THAT BAI! Khong nhan cam bien AS608. Kiem tra nguon/TX/RX."));
    isFingerprintReady = false;
  }

  // Khởi tạo kết nối Wi-Fi
  Serial.printf("[WIFI] Dang ket noi vao mạng: %s... ", WIFI_SSID);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Ket noi WiFi...");
  WiFi.mode(WIFI_STA);
  WiFi.mode(WIFI_STA); // Chỉ kết nối WiFi, không phát AP khi đã có mạng
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startWifi = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startWifi < WIFI_TIMEOUT_MS) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    digitalWrite(LED_YELLOW_PIN, HIGH); // Báo WiFi đã kết nối thành công ngay lập tức
    if (MDNS.begin("diemdanh")) {
      Serial.println(F("[WEB] Truy cap web tai: http://diemdanh.local"));
    }
    setupWebServer();
    Serial.printf("\n[WIFI] Ket noi THANH CONG! IP: %s\n", WiFi.localIP().toString().c_str());
    lcd.setCursor(0, 1);
    lcd.print("WiFi Connected!");
    // Tự động đồng bộ giờ chuẩn từ Internet (NTP GMT+7) cho RTC DS3231
    configTime(7 * 3600, 0, "time.google.com", "pool.ntp.org");
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 8000) && isRtcReady) {
      rtc.adjust(DateTime(timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
                          timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec));
      Serial.println(F("[RTC] Da dong bo gio chuan NTP (GMT+7) thanh cong!"));
    }
    delay(1000);
    // Thử đồng bộ hàng đợi cũ ngay sau khi có mạng
    syncOfflineQueue();
  } else {
    Serial.println(F("\n[WIFI] Ket noi that bai! Hoat dong o che do OFFLINE."));
    lcd.setCursor(0, 1);
    lcd.print("Offline Mode!");
    WiFi.mode(WIFI_AP);
    WiFi.softAP("DiemDanh_ESP32", "12345678"); // Chỉ phát WiFi dự phòng khi mất mạng
    beepWarning();
    delay(1500);
  }

  lcd.clear();
}

// ==========================================
// VÒNG LẶP CHÍNH (LOOP)
// ==========================================
void loop() {
  server.handleClient();
  bool wifiOk = (WiFi.status() == WL_CONNECTED);
  digitalWrite(LED_YELLOW_PIN, wifiOk ? HIGH : LOW); // Có WiFi -> Chỉ Vàng sáng
  digitalWrite(LED_RED_PIN, wifiOk ? LOW : HIGH);     // Mất WiFi -> Chỉ Xanh sáng

  // 1. Kiểm tra các nút nhấn chức năng
  if (digitalRead(BTN_ENROLL_PIN) == LOW) {
    enterEnrollMode();
    lcd.clear();
  } else if (digitalRead(BTN_DELETE_PIN) == LOW) {
    enterDeleteMode();
    lcd.clear();
  } else if (digitalRead(BTN_SYNC_PIN) == LOW) {
    beepShort();
    syncOfflineQueue();
    lcd.clear();
  }

  // 2. Tự động kiểm tra tái kết nối WiFi nếu bị rớt mạng
  if (millis() - lastWifiCheckMillis > 30000) {
    lastWifiCheckMillis = millis();
    if (WiFi.status() != WL_CONNECTED) {
      digitalWrite(LED_YELLOW_PIN, LOW);
      Serial.println(F("[WIFI] Thu ket noi lai..."));
      WiFi.reconnect();
    }
  }

  // 3. Tự động đồng bộ hàng đợi ngoại tuyến theo chu kỳ AUTO_SYNC_INTERVAL_MS
  if (millis() - lastAutoSyncMillis > AUTO_SYNC_INTERVAL_MS) {
    lastAutoSyncMillis = millis();
    if (WiFi.status() == WL_CONNECTED) {
      syncOfflineQueue();
    }
  }

  // 4. Cập nhật màn hình LCD ở trạng thái chờ
  bool wifiOkInit = (WiFi.status() == WL_CONNECTED);
  digitalWrite(LED_YELLOW_PIN, wifiOkInit ? HIGH : LOW);
  digitalWrite(LED_RED_PIN, wifiOkInit ? LOW : HIGH);
  updateIdleDisplay();

  // 5. Kiểm tra và xử lý quét vân tay điểm danh
  if (isFingerprintReady) {
    processFingerprintScanning();
  }

  delay(30); // Giảm tải CPU
}

