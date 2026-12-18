# Hệ Thống Điểm Danh Sinh Viên Bằng Vân Tay (ESP32)

Hệ thống điểm danh sinh viên sử dụng vi điều khiển **ESP32**, cảm biến vân tay **AS608**, lưu trữ dữ liệu ngoại tuyến trên thẻ nhớ **MicroSD** kèm thời gian thực **RTC DS3231**, hiển thị **LCD 1602 I2C** và tự động đồng bộ lên **Google Sheets** qua Wi-Fi.

---

## 1. Tính năng chính

- **Điểm danh bằng vân tay (AS608):** Nhận diện nhanh, lưu trữ tối đa 127 mẫu vân tay trực tiếp trên cảm biến.
- **Lưu trữ kép (Online & Offline):**
  - Khi có Wi-Fi: Gửi trực tiếp dữ liệu điểm danh lên Google Sheets và lưu lịch sử vào thẻ nhớ MicroSD (`/attendance_history.csv`).
  - Khi mất Wi-Fi: Tự động lưu vào hàng đợi (`/unsynced_queue.csv`) trên thẻ nhớ MicroSD và đồng bộ bù khi có mạng trở lại.
- **Thời gian thực (DS3231):** Giữ giờ chính xác ngay cả khi mất điện.
- **Điều khiển bằng nút nhấn & Web nội bộ:**
  - Hỗ trợ đăng ký vân tay mới, xóa vân tay theo từng ID, và đồng bộ thủ công qua nút nhấn hoặc giao diện Web nội bộ của ESP32.
- **Báo hiệu trực quan:** Màn hình LCD 1602 I2C, 3 đèn LED trạng thái (Nguồn, Điểm danh, Wi-Fi) và còi Buzzer.

---

## 2. Sơ đồ nối chân phần cứng (Pinout)

| Thiết bị / Linh kiện | Chân linh kiện | Chân ESP32 (GPIO) | Ghi chú |
| :--- | :--- | :--- | :--- |
| **Cảm biến vân tay AS608** | `TX` | `D16` (RX2) | Nguồn `3.3V` |
| | `RX` | `D17` (TX2) | |
| **LCD 1602 I2C & RTC DS3231** | `SDA` | `D21` | Dùng chung bus I2C |
| | `SCL` | `D22` | Địa chỉ LCD: `0x27` |
| **Module MicroSD (SPI)** | `CS` | `D5` | Nguồn `5V` (VIN) |
| | `SCK` | `D18` | |
| | `MISO` | `D19` | |
| | `MOSI` | `D23` | |
| **Đèn LED trạng thái** | LED Xanh (Nguồn) | `D26` | Luôn sáng khi cấp nguồn |
| | LED Đỏ (Điểm danh) | `D25` | Sáng khi điểm danh thành công |
| | LED Vàng (Wi-Fi) | `D27` | Sáng khi kết nối Wi-Fi thành công |
| **Còi Buzzer (5V qua C1815)** | Chân `B` (qua trở 680Ω - 1kΩ) | `D14` | Kéo thêm trở 10kΩ xuống GND nếu bị kêu lúc boot |
| **Nút nhấn điều khiển** | `BT1` (Đăng ký) | `D34` | Cần trở kéo lên ngoài 10kΩ lên 3.3V |
| | `BT2` (Đồng bộ / Xác nhận) | `D32` | Dùng trở kéo lên nội (`INPUT_PULLUP`) |
| | `BT3` (Xóa vân tay) | `D35` | Cần trở kéo lên ngoài 10kΩ lên 3.3V |

---

## 3. Cài đặt phần mềm và thư viện (Arduino IDE)

### Bước 1: Cài đặt Arduino IDE và Board ESP32
1. Tải và cài đặt **Arduino IDE** (phiên bản 2.x trở lên).
2. Mở Arduino IDE, vào **File → Preferences**.
3. Tại mục **Additional boards manager URLs**, dán đường dẫn sau và nhấn **OK**:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
4. Vào **Tools → Board → Boards Manager...**, tìm từ khóa `esp32` và cài đặt gói **esp32 by Espressif Systems**.
5. Chọn board: **Tools → Board → esp32 → ESP32 Dev Module**.

### Bước 2: Cài đặt các thư viện cần thiết
Vào **Sketch → Include Library → Manage Libraries...** (hoặc nhấn `Ctrl + Shift + I`), tìm và cài đặt lần lượt các thư viện sau:
1. **LiquidCrystal I2C** *(by Frank de Brabander)*
2. **RTClib** *(by Adafruit)*
3. **Adafruit Fingerprint Sensor Library** *(by Adafruit)*
4. **ArduinoJson** *(by Benoit Blanchon)*

*(Các thư viện `WiFi`, `WebServer`, `HTTPClient`, `Wire`, `SPI`, `SD`, `FS` đã có sẵn trong gói board ESP32).*

---

## 4. Thiết lập Google Sheets & Google Apps Script

1. Tạo một file **Google Sheets** mới trên Google Drive, đặt tên một trang tính (tab) là **`Danh_Sach`**.
2. Trên thanh menu của Google Sheets, chọn **Tiện ích mở rộng (Extensions) → Apps Script**.
3. Xóa code mặc định trong trình soạn thảo, copy toàn bộ nội dung file `DiemDanh_ESP32/GoogleAppsScript.js` dán vào và lưu lại (`Ctrl + S`).
4. Chọn **Triển khai (Deploy) → Tạo triển khai mới (New deployment)**:
   - Loại: **Ứng dụng web (Web app)**.
   - Thực thi dưới dạng: **Tôi (Me)**.
   - Người có quyền truy cập: **Bất kỳ ai (Anyone)**.
5. Nhấn **Triển khai**, cấp quyền truy cập cho ứng dụng, sau đó **Sao chép URL Ứng dụng web** (có dạng `https://script.google.com/macros/s/.../exec`).

---

## 5. Cấu hình và nạp code lên ESP32

1. Mở file `DiemDanh_ESP32/DiemDanh_ESP32.ino` bằng Arduino IDE.
2. Mở tab `config.h` và chỉnh sửa các thông số:
   - `WIFI_SSID`: Tên mạng Wi-Fi.
   - `WIFI_PASSWORD`: Mật khẩu Wi-Fi.
   - `GOOGLE_SCRIPT_URL`: Dán URL Web App vừa sao chép ở Bước 4.
3. Mở tab `students_db.h` để cập nhật danh sách sinh viên tương ứng với từng `Finger ID` (`1` – `127`).
4. Kết nối ESP32 với máy tính qua cáp USB, chọn đúng cổng COM trong **Tools → Port**, sau đó nhấn **Upload** (`Ctrl + U`).

*(Lưu ý nguồn cấp: Khi chạy thực tế đầy đủ ngoại vi, nên cấp nguồn qua củ sạc `5V - 2A` thay vì cổng USB máy tính để tránh sụt áp khi Wi-Fi phát sóng).*

---

## 6. Hướng dẫn sử dụng

### Thao tác trên nút nhấn
- **BT1 (Đăng ký vân tay mới):** Nhấn `BT1`, đặt ngón tay lên cảm biến 2 lần theo hướng dẫn trên màn hình LCD để lưu vào ID trống tiếp theo.
- **BT2 (Đồng bộ thủ công):** Nhấn `BT2` để đẩy ngay các dữ liệu còn tồn trong thẻ nhớ SD lên Google Sheets.
- **BT3 (Xóa vân tay):**
  1. Nhấn `BT3` để vào chế độ xóa (`XOA VAN TAY ID:1`).
  2. Nhấn tiếp `BT3` để chuyển lần lượt qua các ID cần xóa (`1 → 2 → 3...`).
  3. Nhấn `BT2` để xác nhận xóa ID đang chọn.

### Truy cập Web quản lý nội bộ
- Khi ESP32 đã kết nối Wi-Fi thành công, truy cập trực tiếp tại địa chỉ: **`http://diemdanh.local`** (hoặc gõ IP hiển thị trên Serial Monitor).
- Khi mất Wi-Fi, ESP32 tự phát Wi-Fi dự phòng:
  - Tên Wi-Fi: `DiemDanh_ESP32` | Mật khẩu: `12345678`
  - Truy cập trình duyệt tại địa chỉ: `http://192.168.4.1`

### Quy ước đèn LED và còi báo
- **Còi Buzzer:**
  - Khởi động: Kêu 1 tiếng ngắn.
  - Bấm nút `BT1`, `BT2`, `BT3`: Kêu 1 tiếng ngắn.
  - Quét vân tay thành công: Kêu 1 tiếng.
  - Quét lỗi: Kêu 2 tiếng.
  - Vân tay chưa đăng ký: Kêu 3 tiếng.
  - Đồng bộ lên Google Sheets thành công: Kêu 1 tiếng dài.
