/**
 * =========================================================================================
 * DỰ ÁN: HỆ THỐNG ĐIỂM DANH SINH VIÊN BẰNG VÂN TAY TÍCH HỢP LƯU TRỮ OFFLINE & ĐỒNG BỘ ONLINE
 * Vi điều khiển: ESP32 DOIT DEVKIT V1 (30 Chân)
 * File cấu hình hệ thống: config.h
 * =========================================================================================
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==========================================
// 1. CẤU HÌNH KẾT NỐI WI-FI VÀ GOOGLE SHEETS
// ==========================================
#define WIFI_SSID           "VIETSET_TECH"            // Tên mạng WiFi
#define WIFI_PASSWORD       "vs68686868"              // Mật khẩu WiFi
#define WIFI_TIMEOUT_MS     10000                     // Thời gian chờ kết nối WiFi (10s)

// URL Web App của Google Apps Script (Đã triển khai dưới dạng "Anyone" có quyền truy cập)
// Định dạng: https://script.google.com/macros/s/AKfycbx.../exec
#define GOOGLE_SCRIPT_URL   "https://script.google.com/macros/s/AKfycbxuSZXuvJoOXOqqqvjqWcDfzP00dxc8SZE6Ki6EnDkNW4LDGfPwWnN7KbJJmZQrC1HI/exec"

// ==========================================
// 2. ĐỊNH NGHĨA CHÂN NGOẠI VI (PINOUT ESP32 30-PIN)
// ==========================================

// Cảm biến vân tay AS608 (Giao tiếp UART qua HardwareSerial 2)
#define FINGERPRINT_RX_PIN  16   // ESP32 RX2 (D16) -> Nối với TX của AS608
#define FINGERPRINT_TX_PIN  17   // ESP32 TX2 (D17) -> Nối với RX của AS608
#define FINGERPRINT_BAUD    57600// Tốc độ Baud mặc định của module AS608

// I2C Bus (Dùng chung cho LCD 1602 và RTC DS3231)
#define I2C_SDA_PIN         21   // ESP32 D21 -> Nối SDA của LCD 1602 và DS3231
#define I2C_SCL_PIN         22   // ESP32 D22 -> Nối SCL của LCD 1602 và DS3231
#define LCD_I2C_ADDR        0x27 // Địa chỉ I2C màn hình LCD (0x27 hoặc 0x3F)
#define LCD_COLS            16
#define LCD_ROWS            2

// Khe cắm thẻ nhớ MicroSD (Giao tiếp SPI VSPI)
#define SD_CS_PIN           5    // ESP32 D5  -> CS (Chip Select)
#define SD_MOSI_PIN         23   // ESP32 D23 -> MOSI
#define SD_MISO_PIN         19   // ESP32 D19 -> MISO
#define SD_SCK_PIN          18   // ESP32 D18 -> SCK

// Chỉ báo trạng thái (LED & Còi Buzzer)
#define LED_RED_PIN         26   // ESP32 D26 -> Đèn báo nguồn (Sáng liên tục - đổi sang LED Xanh)
#define LED_GREEN_PIN       25   // ESP32 D25 -> Báo điểm danh thành công (đổi sang LED Đỏ)
#define LED_YELLOW_PIN      27   // ESP32 D27 -> Báo WiFi kết nối thành công
#define BUZZER_PIN          14   // ESP32 D14 -> Còi báo âm thanh (chuyển khỏi D27 để không đụng LED Vàng)

// Các nút nhấn điều khiển (Buttons)
// Chân 34, 35 là chân INPUT ONLY của ESP32 (cần điện trở kéo ngoài 10k lên 3.3V)
#define BTN_ENROLL_PIN      34   // ESP32 D34 -> Nút Đăng ký vân tay mới (Nhấn nối GND)
#define BTN_DELETE_PIN      35   // ESP32 D35 -> Nút Xóa vân tay (Nhấn nối GND)
#define BTN_SYNC_PIN        32   // ESP32 D32 -> Nút Kích hoạt đồng bộ thủ công (Có pullup nội)

// ==========================================
// 3. CÁC THAM SỐ CẤU HÌNH ĐIỂM DANH
// ==========================================
// Thời gian chống quét vân tay trùng lặp (tính bằng mili-giây)
// Mặc định: 15 phút = 15 * 60 * 1000 = 900.000 ms (để test nhanh có thể để 30000 ms)
#define ANTI_DUPLICATE_INTERVAL_MS   (15 * 60 * 1000UL) 

// Chu kỳ tự động kiểm tra và đồng bộ dữ liệu ngoại tuyến (mili-giây)
#define AUTO_SYNC_INTERVAL_MS        (60 * 1000UL) // Mỗi 1 phút kiểm tra gửi dữ liệu tồn

// Tên các file trên thẻ nhớ MicroSD
#define FILE_ATTENDANCE_HISTORY      "/attendance_history.csv" // Lưu toàn bộ lịch sử
#define FILE_UNSYNCED_QUEUE          "/unsynced_queue.csv"    // Hàng đợi chưa gửi lên Google Sheets
#define FILE_TEMP_QUEUE              "/temp_queue.csv"        // File tạm dùng khi đồng bộ

// Trạng thái giờ học
#define CLASS_START_HOUR    7    // Giờ bắt đầu ca học sáng
#define CLASS_START_MINUTE  30   // 07:30
#define LATE_THRESHOLD_MIN  15   // Sau 07:45 tính là Đi trễ

#endif // CONFIG_H

