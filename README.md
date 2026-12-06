# BÁO CÁO THIẾT KẾ & HƯỚNG DẪN KỸ THUẬT TOÀN DIỆN
## HỆ THỐNG ĐIỂM DANH SINH VIÊN BẰNG VÂN TAY TÍCH HỢP LƯU TRỮ NGOẠI TUYẾN (MICROSD) & ĐỒNG BỘ DỮ LIỆU TRỰC TUYẾN (GOOGLE SHEETS)

---

## 1. TỔNG QUAN DỰ ÁN
Dự án **"Hệ thống điểm danh sinh viên bằng vân tay"** được thiết kế nhằm giải quyết bài toán quản lý hiện diện lớp học trong môi trường giáo dục đại học và cao đẳng. Hệ thống sử dụng vi điều khiển **ESP32 DOIT DEVKIT V1 (30 chân)** kết hợp cảm biến vân tay quang học **AS608**, đồng hồ thời gian thực siêu chính xác **DS3231**, màn hình hiển thị **LCD 1602 (I2C)**, khe cắm thẻ nhớ **MicroSD**, cụm chỉ báo LED/Còi và mạch nguồn dự phòng **UPS 5V không gián đoạn**.

### Các Tính Năng Cốt Lõi:
1. **Nhận diện sinh trắc học vân tay nhanh chóng**: Cảm biến AS608 quét và so khớp vân tay sinh viên trong thời gian < 0.8 giây, xác định chính xác mã ID cá nhân (1 – 127).
2. **Thời gian thực chuẩn xác**: Module RTC DS3231 tích hợp thạch anh bù nhiệt độ (TCXO) ghi nhận mốc thời gian (Năm-Tháng-Ngày Giờ:Phút:Giây) ngay cả khi mất nguồn lưới.
3. **Cơ chế chống điểm danh trùng lặp (Anti-Duplicate Attendance)**: Ngăn chặn sinh viên quét vân tay liên tục hoặc quét hộ bạn bè bằng cửa sổ thời gian khóa cấu hình được (mặc định 15 phút).
4. **Bảo toàn dữ liệu ngoại tuyến (Offline Protection)**: Mọi lượt quét thành công đều được ghi ngay lập tức vào file thẻ nhớ MicroSD định dạng `.csv`.
5. **Tự động đồng bộ hai tầng lên Google Sheets**:
   - Khi có Wi-Fi: Gửi trực tiếp bản ghi lên trang tính Google Sheets qua giao thức HTTPS Web App.
   - Khi mất Wi-Fi: Tự động lưu vào hàng đợi `unsynced_queue.csv` trên thẻ nhớ. Khi Wi-Fi hoạt động trở lại, thiết bị tự động quét hàng đợi và gửi bù toàn bộ dữ liệu chưa gửi.
6. **Chỉ báo đa giác quan trực quan**: LED Xanh (Thành công/Đúng giờ), LED Đỏ (Lỗi/Chưa đăng ký/Trùng lặp), Còi Buzzer phát âm thanh phản hồi phân biệt rõ ràng.
7. **Nguồn dự phòng UPS 5V liền mạch (Zero-Interrupt)**: Sử dụng pin Lithium 18650 và diode chuyển mạch Schottky, đảm bảo khi cúp điện lưới, hệ thống tiếp tục chạy liên tục 8 – 10 giờ mà không bị reset.

---

## 2. DANH MỤC LINH KIỆN VÀ THÔNG SỐ KỸ THUẬT (BOM)

| STT | Tên Linh Kiện / Module | Thông Số Kỹ Thuật Chính | Vai Trò Trong Hệ Thống |
| :---: | :--- | :--- | :--- |
| **1** | **ESP32 DOIT DevKit V1 (30 Pin)** | Dual Core Xtensa 240MHz, 520KB SRAM, Wi-Fi 2.4GHz 802.11 b/g/n, Bluetooth v4.2 | Vi điều khiển trung tâm xử lý thuật toán, mạng và điều khiển ngoại vi |
| **2** | **Cảm biến vân tay AS608** | Cảm biến quang học 500 DPI, UART 57600 bps, dung lượng 127 - 300 mẫu vân tay | Thu nhận ảnh vân tay, trích xuất đặc trưng và so khớp sinh trắc học |
| **3** | **Module RTC DS3231** | Giao tiếp I2C, tích hợp thạch anh bù nhiệt TCXO, sai số < 2 phút/năm, khay pin CR2032 | Cung cấp thời gian thực chuẩn xác phục vụ ghi log điểm danh |
| **4** | **Màn hình LCD 1602 + PCF8574** | 16 ký tự x 2 dòng, giao tiếp I2C (địa chỉ 0x27 / 0x3F), nguồn 5V, đèn nền xanh lam | Hiển thị thời gian thực, trạng thái kết nối Wi-Fi, tên sinh viên và kết quả |
| **5** | **Module khe thẻ MicroSD (SPI)** | Chuẩn giao tiếp SPI (VSPI), hỗ trợ thẻ FAT16/FAT32 đến 32GB, IC chuyển mức áp 3.3V | Lưu trữ cơ sở dữ liệu điểm danh offline vĩnh viễn và hàng đợi đồng bộ |
| **6** | **Mạch sạc pin TP4056 + Bảo vệ** | Điện áp vào 5V (Type-C / MicroUSB), dòng sạc 1A CC/CV, tích hợp IC bảo vệ DW01 + FS8205 | Nạp pin 18650 an toàn, tự ngắt khi đầy, bảo vệ quá dòng / xả cạn |
| **7** | **Cell Pin Lithium 18650** | 3.7V tiêu chuẩn (4.2V sạc đầy), dung lượng 2600mAh – 3400mAh (Panasonic/LG/Samsung) | Nguồn năng lượng dự phòng duy trì hoạt động khi mất điện |
| **8** | **Mạch tăng áp Boost MT3608** | Đầu vào 2V – 24V, ngõ ra điều chỉnh cố định 5.0V, dòng cực đại 2A | Nâng điện áp từ pin 3.7V lên 5.0V cấp cho chân VIN của ESP32 |
| **9** | **Diode Schottky SS34 / 1N5822** | 3A 40V, sụt áp thuận cực thấp Vf ≈ 0.28V - 0.32V | Ghép chuyển nguồn tự động giữa Adapter lưới và Pin dự phòng (Zero Delay) |
| **10**| **Tụ hóa 1000µF / 16V + 100nF** | Tụ hóa lọc nguồn VIN + Tụ gốm khử nhiễu cao tần | Duy trì điện áp trong thời gian chuyển mạch nguồn micro-giây |
| **11**| **Cụm Đèn LED 5mm + Còi Buzzer** | 1x LED Xanh lá, 1x LED Đỏ, 1x Buzzer Active 5V, 2x Trở 220Ω, 1x Trở 1kΩ, 1x Transistor C1815 | Phát tín hiệu thị giác và thính giác phản hồi tức thì cho người dùng |
| **12**| **Cụm 3 Nút nhấn 4 chân (Tactile)** | 3x Nút nhấn vỏ nhựa 6x6x5mm hoặc 12x12mm, 2x Điện trở kéo ngoài 10kΩ | Nút Đăng ký (Enroll), Nút Xóa (Delete), Nút Ép đồng bộ (Sync) |

---

## 3. SƠ ĐỒ KHỐI HỆ THỐNG VÀ LƯU ĐỒ THUẬT TOÁN

### 3.1. Sơ đồ khối chức năng (Block Diagram)

```mermaid
flowchart TD
    subgraph POWER_SYSTEM ["HỆ THỐNG NGUỒN DỰ PHÒNG UPS 5V"]
        AC_IN["Adapter 5V/2A (Lưới)"] -->|Diode D1 SS34| V_BUS["Đường Nguồn Chung 5V"]
        AC_IN -->|Nạp pin| CHG["Module Sạc TP4056 + BMS"]
        CHG --> BAT["Pin 18650 (3.7V 2600mAh)"]
        BAT --> BOOST["Mạch Boost 5V (MT3608)"]
        BOOST -->|Diode D2 SS34| V_BUS
        V_BUS -->|VIN / GND| ESP32_MAIN
    end

    subgraph MCU ["KHỐI ĐIỀU KHIỂN TRUNG TÂM (ESP32 DOIT 30-PIN)"]
        ESP32_MAIN["ESP-WROOM-32 (Dual Core 240MHz)"]
    end

    subgraph INPUTS ["KHỐI CẢM BIẾN & ĐIỀU KHIỂN"]
        AS608["Cảm biến vân tay AS608"] <-->|UART2: RX2/TX2| ESP32_MAIN
        DS3231["RTC DS3231 Thời gian thực"] <-->|I2C: SDA/SCL| ESP32_MAIN
        BTNS["3 Nút Nhấn: Enroll, Delete, Sync"] -->|GPIO 34, 35, 32| ESP32_MAIN
    end

    subgraph OUTPUTS ["KHỐI HIỂN THỊ & CẢNH BÁO"]
        ESP32_MAIN -->|I2C: SDA/SCL| LCD1602["LCD 1602 + PCF8574"]
        ESP32_MAIN -->|GPIO 25, 26, 27| INDICATORS["LED Xanh + LED Đỏ + Còi Buzzer"]
    end

    subgraph STORAGE_CLOUD ["KHỐI LƯU TRỮ & ĐỒNG BỘ"]
        ESP32_MAIN <-->|SPI (VSPI): D5, 18, 19, 23| SD_CARD["MicroSD Card (Offline History & Queue)"]
        ESP32_MAIN <-->|Wi-Fi HTTPS POST / JSON| GAS["Google Apps Script API"]
        GAS --> GSHEET["Google Sheets Database"]
    end
```

---

### 3.2. Lưu đồ giải thuật điểm danh & đồng bộ tự động

```mermaid
flowchart TD
    START(["Khởi động hệ thống ESP32"]) --> INIT["Khởi tạo I2C, LCD, RTC, Thẻ SD, AS608, Wi-Fi"]
    INIT --> CHECK_QUEUE{"Kiểm tra hàng đợi SD<br/>(unsynced_queue.csv)?"}
    CHECK_QUEUE -- "Có dữ liệu & Có Wi-Fi" --> DO_SYNC["Đồng bộ từng dòng lên Google Sheets<br/>Xóa queue khi thành công"]
    CHECK_QUEUE -- "Không có / Mất Wi-Fi" --> IDLE_LOOP
    DO_SYNC --> IDLE_LOOP["Hiển thị màn hình chờ (Giờ RTC, Ngày, Trạng thái Wi-Fi)"]

    IDLE_LOOP --> SCAN{"Có ngón tay chạm cảm biến AS608?"}
    SCAN -- "Không" --> BTN_CHECK{"Có nhấn nút điều khiển?"}
    BTN_CHECK -- "Nút Enroll" --> ENROLL_MODE["Quy trình lấy mẫu & lưu ID mới"]
    BTN_CHECK -- "Nút Delete" --> DELETE_MODE["Quy trình xóa vân tay theo ID"]
    BTN_CHECK -- "Nút Sync" --> DO_SYNC
    BTN_CHECK -- "Không" --> AUTO_CHECK{"Đến chu kỳ tự kiểm tra Wi-Fi (60s)?"}
    AUTO_CHECK -- "Đúng" --> DO_SYNC
    AUTO_CHECK -- "Sai" --> IDLE_LOOP

    SCAN -- "Có" --> CAPTURE["Chụp ảnh & Trích xuất đặc trưng"]
    CAPTURE --> MATCH{"Khớp với ID trong AS608?"}
    
    MATCH -- "Không khớp" --> ERR_NOT_FOUND["LED Đỏ sáng + 3 tiếng bíp<br/>LCD: 'Khong hop le! Chua dang ky'"]
    ERR_NOT_FOUND --> IDLE_LOOP

    MATCH -- "Khớp ID (1..127)" --> ANTI_DUP{"Kiểm tra chống trùng:<br/>millis() - lastTime < 15 phút?"}
    ANTI_DUP -- "Đúng (Bị trùng lặp)" --> ERR_DUP["LED Đỏ nháy + 1 bíp dài<br/>LCD: 'Da diem danh roi!'"]
    ERR_DUP --> IDLE_LOOP

    ANTI_DUP -- "Hợp lệ" --> UPDATE_TIME["Cập nhật mốc giờ điểm danh<br/>LED Xanh + 2 bíp ngắn thân thiện<br/>LCD: Tên SV, MSSV, 'Dung gio'"]
    UPDATE_TIME --> SAVE_SD["Ghi ngay vào file thẻ nhớ<br/>attendance_history.csv"]
    SAVE_SD --> WIFI_ONLINE{"Wi-Fi có đang kết nối?"}

    WIFI_ONLINE -- "CÓ MẠNG" --> SEND_HTTP["Gửi HTTPS POST lên Google Apps Script"]
    SEND_HTTP --> HTTP_RES{"Mã phản hồi HTTP = 200 / 302?"}
    HTTP_RES -- "Thành công" --> LCD_OK["LCD hiển thị ký hiệu [OK]"]
    HTTP_RES -- "Lỗi mạng" --> QUEUE_OFFLINE

    WIFI_ONLINE -- "MẤT MẠNG" --> QUEUE_OFFLINE["Ghi bản ghi vào hàng đợi<br/>unsynced_queue.csv<br/>LCD hiển thị ký hiệu [SD]"]
    LCD_OK --> DELAY_RESTORE["Chờ 2 giây -> Quay lại màn hình chờ"]
    QUEUE_OFFLINE --> DELAY_RESTORE
    DELAY_RESTORE --> IDLE_LOOP
    ENROLL_MODE --> IDLE_LOOP
    DELETE_MODE --> IDLE_LOOP
```

---

## 4. BẢNG NỐI DÂY CHI TIẾT (PINOUT MAPPING)

Sơ đồ chân được thiết kế chuẩn xác theo đúng module **ESP32 DOIT DEVKIT V1 30-PIN** (như hình chân linh kiện bạn đã cung cấp):

```
                     ┌──────────────────┐
                     │    ESP32 DOIT    │
            EN ──[ 1]│                  │[30]── D23 (SD_MOSI)
      (36)  VP ──[ 2]│                  │[29]── D22 (I2C_SCL)
      (39)  VN ──[ 3]│                  │[28]── TX0
  BTN_ENROLL   D34 ──[ 4]│                  │[27]── RX0
  BTN_DELETE   D35 ──[ 5]│                  │[26]── D21 (I2C_SDA)
  BTN_SYNC     D32 ──[ 6]│                  │[25]── D19 (SD_MISO)
               D33 ──[ 7]│                  │[24]── D18 (SD_SCK)
  LED_GREEN    D25 ──[ 8]│                  │[23]── D5  (SD_CS)
  LED_RED      D26 ──[ 9]│                  │[22]── TX2 (AS608_RX - GPIO17)
  BUZZER       D27 ──[10]│                  │[21]── RX2 (AS608_TX - GPIO16)
               D14 ──[11]│                  │[20]── D4
               D12 ──[12]│                  │[19]── D2  (Onboard LED)
               D13 ──[13]│                  │[18]── D15
               GND ──[14]│                  │[17]── GND
      (+5V)    VIN ──[15]│                  │[16]── 3.3V (VCC OUT)
                     └──────────────────┘
```

### 4.1. Bảng kết nối chi tiết từng cụm chức năng

| Chân ESP32 | Chân Module Ngoại Vi | Tên Module | Màu Dây Đề Xuất | Chức Năng Kỹ Thuật |
| :--- | :--- | :--- | :--- | :--- |
| **RX2 (GPIO16)** | **TX (Chân 2)** | Cảm biến vân tay AS608 | Vàng (Yellow) | ESP32 nhận dữ liệu UART từ AS608 |
| **TX2 (GPIO17)** | **RX (Chân 3)** | Cảm biến vân tay AS608 | Xanh lá (Green) | ESP32 gửi lệnh điều khiển tới AS608 |
| **3.3V** | **VCC (Chân 1)** | Cảm biến vân tay AS608 | Đỏ (Red) | Nguồn 3.3V (khuyên dùng để logic chuẩn 3.3V) |
| **GND** | **GND (Chân 4)** | Cảm biến vân tay AS608 | Đen (Black) | Nối đất chung |
| **D21 (GPIO21)** | **SDA** | LCD 1602 (PCF8574) & DS3231 | Xanh dương | Đường dữ liệu I2C Bus chung |
| **D22 (GPIO22)** | **SCL** | LCD 1602 (PCF8574) & DS3231 | Vàng | Đường xung nhịp I2C Clock chung |
| **VIN (+5V)** | **VCC** | Màn hình LCD 1602 | Đỏ | LCD 1602 dùng 5V để có độ tương phản tốt nhất |
| **3.3V** | **VCC** | Module RTC DS3231 | Đỏ cam | 3.3V an toàn (không gây phồng pin CR2032) |
| **GND** | **GND** | LCD 1602 & DS3231 | Đen | Nối đất chung |
| **D5 (GPIO5)** | **CS** | Khe cắm MicroSD | Tím (Purple) | Chip Select chuẩn SPI |
| **D18 (GPIO18)** | **SCK** | Khe cắm MicroSD | Trắng (White) | Serial Clock SPI |
| **D19 (GPIO19)** | **MISO** | Khe cắm MicroSD | Xanh da trời | Master In Slave Out (Đọc thẻ) |
| **D23 (GPIO23)** | **MOSI** | Khe cắm MicroSD | Cam (Orange) | Master Out Slave In (Ghi thẻ) |
| **VIN (+5V)** | **VCC** | Khe cắm MicroSD | Đỏ | Module thẻ nhớ có sẵn AMS1117-3.3V hạ áp |
| **GND** | **GND** | Khe cắm MicroSD | Đen | Nối đất chung |
| **D34 (GPIO34)** | **Nút nhấn 1** | Nút Đăng Ký (Enroll) | Xanh lá | Nhấn nối đất GND (Có trở kéo ngoài 10k lên 3.3V) |
| **D35 (GPIO35)** | **Nút nhấn 2** | Nút Xóa (Delete) | Cam đỏ | Nhấn nối đất GND (Có trở kéo ngoài 10k lên 3.3V) |
| **D32 (GPIO32)** | **Nút nhấn 3** | Nút Đồng Bộ (Sync) | Xanh biển | Nhấn nối đất GND (Bật pull-up nội `INPUT_PULLUP`) |
| **D25 (GPIO25)** | **Anode (+) LED Xanh** | Đèn báo Thành công | Xanh lá | Nối tiếp điện trở 220Ω xuống GND |
| **D26 (GPIO26)** | **Anode (+) LED Đỏ** | Đèn báo Lỗi / Trùng | Đỏ | Nối tiếp điện trở 220Ω xuống GND |
| **D27 (GPIO27)** | **Cực dương Còi** | Còi Buzzer 5V | Vàng | Kích qua Transistor NPN C1815 hoặc còi 3.3V |
| **VIN (Pin 15)** | **+5V OUT** | Mạch UPS 5V Dự phòng | Đỏ lớn | Nguồn 5V DC chính nuôi toàn bộ board mạch |
| **GND (Pin 14)** | **GND OUT** | Mạch UPS 5V Dự phòng | Đen lớn | Mass chung toàn hệ thống |

> [!IMPORTANT]
> **Lưu ý chân GPIO34 và GPIO35:** Hai chân này trên ESP32 là **INPUT ONLY** (chỉ có chức năng ngõ vào), bên trong không có điện trở kéo lên nội (Internal Pull-up). Do đó, bạn bắt buộc phải hàn một điện trở **10kΩ** từ chân D34 lên nguồn 3.3V và một điện trở **10kΩ** từ chân D35 lên nguồn 3.3V. Chân còn lại của nút nhấn nối vào Mass (GND).

---

### 4.2. Bóc Tách Chi Tiết Từng Chân Của Toàn Bộ Linh Kiện (Component Pinout Breakdown)

Dưới đây là bảng đối chiếu chân chi tiết từng module độc lập giúp bạn thao tác hàn mạch và kiểm tra nối dây không thể nhầm lẫn:

#### 1. Cảm Biến Vân Tay Quang Học AS608 (Bo Mạch ZA620_M5 - 8 Chân Chuẩn Thực Tế)
*Khớp chính xác 100% với silkscreen hàng chân bo mạch ZA620_M5 trong ảnh thực tế bạn vừa cung cấp:*

```
  ┌─────────────────────────────────────────────────────────────┐
  │                   BO MẠCH ZA620_M5 / AS608                  │
  │                                                             │
  │   [D-]   [D+]   [Vt]  [WAK]  [GND]  [RXD]  [TXD]   [Vi]     │
  │   (1)    (2)    (3)    (4)    (5)    (6)    (7)    (8)      │
  │    │      │      │      │      │      │      │      │       │
  │    NC     NC     NC     NC    GND    TX2    RX2    3.3V     │
  │                                     (GPIO17)(GPIO16)        │
  └─────────────────────────────────────────────────────────────┘
```

##### BẢNG ĐỐI SOÁT MÀU DÂY THỰC TẾ TRÊN CÁP VỚI CHÂN ESP32:
*(Khớp chính xác với chùm cáp 6 dây nhiều màu trong ảnh bạn đang cầm trên tay: Đỏ, Vàng, Xanh lá, Xanh dương, Tím, Đen)*

| Ký Hiệu Trên Bo ZA620 | Màu Dây Cáp Thực Tế | Vị Trí Đầu Jack Trắng | Nối Đến Chân ESP32 | Chức Năng Kỹ Thuật |
| :---: | :---: | :---: | :---: | :--- |
| **`Vi`** | 🔴 **Màu ĐỎ (Red)** | Dây ngoài cùng (Pin 1) | **3.3V** (Pin 16/30 ESP32) | **Cấp nguồn dương 3.3V** nuôi cảm biến |
| **`TXD`** | 🟡 **Màu VÀNG (Yellow)** | Dây thứ 2 | **RX2 (GPIO16)** | **Chân truyền dữ liệu từ cảm biến về ESP32** |
| **`RXD`** | 🟢 **Màu XANH LÁ (Green)**| Dây thứ 3 | **TX2 (GPIO17)** | **Chân nhận lệnh từ ESP32 gửi sang cảm biến** |
| **`GND`** | ⚫ **Màu ĐEN (Black)** *(hoặc Xanh dương)* | Dây Mass | **GND** (Pin 14/17 ESP32) | **Nối Mass chung toàn hệ thống** |
| **`WAK`** | 🟣 **Màu TÍM (Purple)** | Dây ngắt | *Để trống (NC)* | Báo chạm ngón tay (Mức HIGH khi chạm) |
| **`Vt`** | 🔵 **Màu XANH DƯƠNG (Blue)** | Dây Touch 3.3V | *Để trống (NC)* | Nguồn cấp cho cảm ứng chạm (Option) |
| **`D+`** | *Không nối dây trên jack 6p* | - | *Để trống (NC)* | Chuẩn USB (Chỉ dùng khi nối máy tính) |
| **`D-`** | *Không nối dây trên jack 6p* | - | *Để trống (NC)* | Chuẩn USB (Chỉ dùng khi nối máy tính) |

> [!TIP]
> **Cách kiểm tra nhanh bằng Đồng hồ vạn năng (VOM):**
> 1. Để đồng hồ ở thang đo **Thông mạch (Bíp)**.
> 2. Đặt que đen vào pad `GND` mép trái bo `ZA620_M5`. Chạm que đỏ vào các đầu dây jack cắm trắng $\rightarrow$ Dây nào phát tiếng kêu "Bíp" chính là dây **GND**.
> 3. Pad `Vi` thông mạch trực tiếp với dây màu **ĐỎ**.
> 4. Pad `TXD` thông mạch với dây màu **VÀNG**.
> 5. Pad `RXD` thông mạch với dây màu **XANH LÁ**.
> 6. *Khi cắm vào ESP32:* Chỉ cần đấu đúng **4 dây chính**: **Đỏ (3.3V)**, **Đen (GND)**, **Vàng (RX2 - GPIO16)**, **Xanh lá (TX2 - GPIO17)** là cảm biến sáng đèn và hoạt động hoàn hảo!

#### 2. Module Đồng Hồ Thời Gian Thực RTC DS3231 (Hàng Chân Cong 6-Pin)
*Khớp với hình ảnh module DS3231 ZS-042 có khay pin CR2032 thực tế trong dự án:*
| Thứ Tự | Ký Hiệu Chân | Kiểu Tín Hiệu | Nối Đến Chân ESP32 | Chức Năng Kỹ Thuật |
| :---: | :---: | :---: | :---: | :--- |
| **Chân 1** | **32K** | Output 32.768kHz | *Để trống (NC)* | Xung dao động thạch anh ngõ ra (Không sử dụng) |
| **Chân 2** | **SQW** | Square Wave / INT | *Để trống (NC)* | Ngắt báo thức / Xung vuông (Không sử dụng) |
| **Chân 3** | **SCL** | I2C Clock | **D22 (GPIO22)** | Xung nhịp đồng hồ I2C Bus |
| **Chân 4** | **SDA** | I2C Data | **D21 (GPIO21)** | Đường truyền nhận dữ liệu I2C Bus |
| **Chân 5** | **VCC** | Power (2.3V - 5.5V) | **3.3V** | Nguồn nuôi (Cấp 3.3V để bảo vệ pin CR2032 không bị sạc phồng) |
| **Chân 6** | **GND** | Power Ground | **GND** | Nối Mass chung |

#### 3. Màn Hình LCD 1602 Kèm Module Giao Tiếp I2C PCF8574 (4-Pin Header)
| Thứ Tự | Ký Hiệu Chân | Mức Điện Áp | Nối Đến Chân ESP32 | Chức Năng Kỹ Thuật |
| :---: | :---: | :---: | :---: | :--- |
| **Chân 1** | **GND** | 0V | **GND** | Nối Mass chung |
| **Chân 2** | **VCC** | +5V DC | **VIN (+5V)** | Cấp 5V để đèn nền sáng rõ và chữ có độ tương phản nét nhất |
| **Chân 3** | **SDA** | 3.3V Logic | **D21 (GPIO21)** | Dữ liệu I2C (Chung đường với DS3231) |
| **Chân 4** | **SCL** | 3.3V Logic | **D22 (GPIO22)** | Xung nhịp I2C (Chung đường với DS3231) |

#### 4. Module Khe Thẻ Nhớ MicroSD Chuẩn SPI (6-Pin Header)
| Thứ Tự | Ký Hiệu Chân | Chuẩn SPI | Nối Đến Chân ESP32 | Chức Năng Kỹ Thuật |
| :---: | :---: | :---: | :---: | :--- |
| **Chân 1** | **CS** | Chip Select | **D5 (GPIO5)** | Chọn chip SPI đọc ghi thẻ |
| **Chân 2** | **SCK** | Serial Clock | **D18 (GPIO18)** | Xung nhịp đồng hồ SPI Bus |
| **Chân 3** | **MOSI** | Master Out Slave In | **D23 (GPIO23)** | Dữ liệu từ ESP32 ghi vào thẻ nhớ |
| **Chân 4** | **MISO** | Master In Slave Out | **D19 (GPIO19)** | Dữ liệu từ thẻ nhớ đọc về ESP32 |
| **Chân 5** | **VCC** | Power In (+5V) | **VIN (+5V)** | Nguồn cấp (Module tích hợp IC AMS1117-3.3V hạ áp) |
| **Chân 6** | **GND** | Power Ground | **GND** | Nối Mass chung |

#### 5. Cụm 3 Nút Nhấn Điều Khiển (Tactile Push Buttons)
| Tên Nút | Chân 1 Nút Nhấn | Chân 2 Nút Nhấn | Điện Trở Kéo (Pull-up) | Chức Năng Khi Nhấn |
| :--- | :--- | :---: | :--- | :--- |
| **BTN_ENROLL** | Nối **D34 (GPIO34)** | Nối **GND** | **Trở kéo ngoài 10kΩ lên 3.3V** | Vào chế độ lấy mẫu đăng ký vân tay mới |
| **BTN_DELETE** | Nối **D35 (GPIO35)** | Nối **GND** | **Trở kéo ngoài 10kΩ lên 3.3V** | Vào chế độ xóa mã vân tay |
| **BTN_SYNC** | Nối **D32 (GPIO32)** | Nối **GND** | Dùng trở kéo nội `INPUT_PULLUP` | Ép kiểm tra mạng và đồng bộ thẻ SD ngay lập tức |

#### 6. Cụm Chỉ Báo LED & Còi Buzzer
| Thiết Bị | Cực Dương (+) | Cực Âm (-) / Mass | Linh Kiện Phụ Trợ | Tín Hiệu Phản Hồi |
| :--- | :--- | :--- | :--- | :--- |
| **LED Xanh** | Nối chân **D25 (GPIO25)** | Nối **GND** | Nối tiếp 01 điện trở $220\Omega$ hạn dòng | Sáng khi điểm danh thành công / Đúng giờ |
| **LED Đỏ** | Nối chân **D26 (GPIO26)** | Nối **GND** | Nối tiếp 01 điện trở $220\Omega$ hạn dòng | Nhấp nháy khi không khớp / Bị quét trùng lặp |
| **Còi Buzzer 5V**| Nối chân **D27 (GPIO27)** | Nối **GND** | Transistor C1815 hoặc điều khiển trực tiếp | Bíp ngắn 2 lần (OK), bíp dài 1 lần (Trùng), bíp 3 lần (Lỗi) |

#### 7. Khối Nguồn Dự Phòng UPS 5V 18650 Không Gián Đoạn (Seamless Switchover)
| Khối Linh Kiện | Ký Hiệu Đầu Chân | Nối Đến Đâu | Ý Nghĩa Kỹ Thuật |
| :--- | :--- | :--- | :--- |
| **Cổng Adapter 5V** | Chân Dương (+5V) | Anode Diode D1 (SS34) & IN+ của TP4056 | Nguồn điện lưới chính |
| | Chân Âm (GND) | IN- của TP4056 & GND chung | Mass nguồn lưới |
| **Mạch Sạc TP4056** | BAT+ / BAT- | Cực (+) và Cực (-) của Cell pin 18650 | Nạp pin Li-ion theo chuẩn CC/CV, ngắt khi đạt 4.2V |
| | OUT+ / OUT- | VIN+ và VIN- của Mạch Boost MT3608 | Ngõ ra bảo vệ BMS chống quá tải / xả cạn |
| **Mạch Boost MT3608**| VOUT+ (Chỉnh 4.8V) | Anode Diode D2 (SS34) | Nâng áp từ pin 3.7V lên 4.8V – 5.0V |
| | VOUT- | GND chung | Mass mạch tăng áp |
| **Hội Tụ Nguồn (+5V_BUS)**| Cathode D1 & D2 chập lại | Cấp thẳng vào chân **VIN** của ESP32 | Đường cấp điện áp không gián đoạn (Zero Interrupt) |
| **Tụ Lọc Nguồn** | Tụ Hóa 1000µF / 16V | Mắc song song giữa +5V_BUS và GND | Xả bù sụt áp tức thời trong thời gian chuyển mạch < 10ns |

#### 8. Toàn Bộ 30 Chân Của ESP32 DOIT DEVKIT V1 (Đối Soát Hoàn Toàn)
*Theo đúng cấu trúc Symbol Altium trong ảnh đính kèm của bạn:*
| STT | Tên Chân Altium | Vị Trí Pin | GPIO / Chức Năng Board | Thiết Bị Ngoại Vi Kết Nối |
| :---: | :---: | :---: | :---: | :--- |
| **1** | **EN** | Cột Trái - Hàng 1 | CHIP_PU (Reset) | Nút bấm Reset trên board |
| **2** | **VP** | Cột Trái - Hàng 2 | GPIO36 (ADC1_CH0) | *Để trống (NC)* |
| **3** | **VN** | Cột Trái - Hàng 3 | GPIO39 (ADC1_CH3) | *Để trống (NC)* |
| **4** | **D34** | Cột Trái - Hàng 4 | GPI34 (Input Only) | **Nút nhấn BTN_ENROLL** (Đăng ký mới) |
| **5** | **D35** | Cột Trái - Hàng 5 | GPI35 (Input Only) | **Nút nhấn BTN_DELETE** (Xóa vân tay) |
| **6** | **D32** | Cột Trái - Hàng 6 | GPIO32 (I/O) | **Nút nhấn BTN_SYNC** (Đồng bộ thủ công) |
| **7** | **D33** | Cột Trái - Hàng 7 | GPIO33 (I/O) | *Để trống (NC)* |
| **8** | **D25** | Cột Trái - Hàng 8 | GPIO25 (DAC1) | **LED XANH** (Báo thành công / Đúng giờ) |
| **9** | **D26** | Cột Trái - Hàng 9 | GPIO26 (DAC2) | **LED ĐỎ** (Báo lỗi / Quét trùng lặp) |
| **10** | **D27** | Cột Trái - Hàng 10 | GPIO27 (I/O) | **CÒI BUZZER** (Phát tín hiệu âm thanh) |
| **11** | **D14** | Cột Trái - Hàng 11 | GPIO14 (HSPI_CLK) | *Để trống (NC)* |
| **12** | **D12** | Cột Trái - Hàng 12 | GPIO12 (MTDI) | *Để trống (NC - Tránh strapping pin)* |
| **13** | **D13** | Cột Trái - Hàng 13 | GPIO13 (MTCK) | *Để trống (NC)* |
| **14** | **GND** | Cột Trái - Hàng 14 | Ground 0V | **Nối Mass chung toàn hệ thống** |
| **15** | **VIN** | Cột Trái - Hàng 15 | Power Input +5V | **Nhận nguồn +5V_BUS từ Mạch UPS** |
| **16** | **D23** | Cột Phải - Hàng 1 | GPIO23 (VSPI_MOSI) | **Thẻ MicroSD: Chân MOSI** |
| **17** | **D22** | Cột Phải - Hàng 2 | GPIO22 (I2C_SCL) | **LCD 1602 & DS3231: Chân SCL** |
| **18** | **TX0** | Cột Phải - Hàng 3 | GPIO1 (UART0_TX) | Cổng USB nạp firmware / Serial Monitor |
| **19** | **RX0** | Cột Phải - Hàng 4 | GPIO3 (UART0_RX) | Cổng USB nạp firmware / Serial Monitor |
| **20** | **D21** | Cột Phải - Hàng 5 | GPIO21 (I2C_SDA) | **LCD 1602 & DS3231: Chân SDA** |
| **21** | **D19** | Cột Phải - Hàng 6 | GPIO19 (VSPI_MISO) | **Thẻ MicroSD: Chân MISO** |
| **22** | **D18** | Cột Phải - Hàng 7 | GPIO18 (VSPI_SCK) | **Thẻ MicroSD: Chân SCK** |
| **23** | **D5** | Cột Phải - Hàng 8 | GPIO5 (VSPI_CS) | **Thẻ MicroSD: Chân CS** |
| **24** | **TX2** | Cột Phải - Hàng 9 | GPIO17 (UART2_TX) | **Cảm biến AS608: Chân RX (Dây Xanh)** |
| **25** | **RX2** | Cột Phải - Hàng 10 | GPIO16 (UART2_RX) | **Cảm biến AS608: Chân TX (Dây Vàng)** |
| **26** | **D4** | Cột Phải - Hàng 11 | GPIO4 (I/O) | *Để trống (NC)* |
| **27** | **D2** | Cột Phải - Hàng 12 | GPIO2 (Onboard LED) | Đèn LED xanh tích hợp trên board ESP32 |
| **28** | **D15** | Cột Phải - Hàng 13 | GPIO15 (MTDO) | *Để trống (NC)* |
| **29** | **GND** | Cột Phải - Hàng 14 | Ground 0V | **Nối Mass chung toàn hệ thống** |
| **30** | **3.3V** | Cột Phải - Hàng 15 | Power Output 3.3V | **Cấp nguồn 3.3V cho AS608, DS3231, Trở kéo** |

---

## 5. THIẾT KẾ MẠCH NGUỒN DỰ PHÒNG UPS 5V (SEAMLESS SWITCHOVER)

### 5.1. Sơ đồ nguyên lý mạch chuyển nguồn không ngắt
Để đảm bảo thiết bị không bao giờ bị gián đoạn hay khởi động lại (reset) khi mất điện lưới, mạch nguồn sử dụng kỹ thuật ghép đôi Diode Schottky kép:

```
[Adapter 5V/2A] ──┬──[Diode D1: SS34]───────────────┬──────> Cấp vào chân VIN ESP32 (+5V)
                  │                                  │
                  └──> [Mạch Sạc TP4056]             │
                             │                       │
                       [Pin 18650 3.7V]              │  (Tụ hóa 1000µF/16V
                             │                       │   nối song song lọc phẳng)
                       [Boost MT3608 (3.7V->5V)]     │
                             │                       │
                             └──[Diode D2: SS34]────┘
```

### 5.2. Nguyên lý chuyển đổi tự động
1. **Khi có điện lưới (Adapter 5V):**
   - Điện áp từ Adapter là 5.0V. Đi qua Diode D1 (SS34) sụt áp ~0.3V, tại ngõ ra đạt khoảng **4.7V**.
   - Mạch Boost MT3608 được tinh chỉnh biến trở để điện áp ngõ ra của nó đạt **4.5V**.
   - Vì điện áp phía Adapter ($4.7\text{V}$) cao hơn phía Boost ($4.5\text{V}$), nên Diode D2 bị phân cực ngược (khóa hoàn toàn). Pin 18650 không hề bị xả điện.
   - Đồng thời, nhánh rẽ từ cổng 5V Adapter đi vào module TP4056 để nạp đầy pin 18650 với thuật toán CC/CV tiêu chuẩn. Khi pin đầy ($4.2\text{V}$), đèn LED xanh trên module TP4056 tự sáng báo đầy.
2. **Khi xảy ra sự cố mất điện:**
   - Điện áp Adapter tụt về 0V ngay lập tức. Diode D1 ngưng dẫn.
   - Diode D2 lập tức được phân cực thuận, dòng điện từ mạch Boost (được nuôi từ pin 18650) lập tức tràn qua D2 cấp thẳng vào đường VIN.
   - Thời gian đóng mở của diode Schottky SS34 nhỏ hơn **10 nano-giây** ($< 10\text{ns}$).
   - Tụ điện hóa $1000\mu\text{F}$ xả năng lượng bù vào trong khoảng thời gian chuyển đổi, giữ cho điện áp đường VIN hoàn toàn phẳng (độ gợn sóng $< 0.1\text{V}$), **ESP32 hoàn toàn không nhận thấy sự gián đoạn nguồn và không bị Reset**.

---

## 6. HƯỚNG DẪN CÀI ĐẶT GOOGLE SHEETS & GOOGLE APPS SCRIPT (TỪNG BƯỚC)

Hệ thống sử dụng **Google Apps Script** làm Webhook API trung gian, nhận JSON từ ESP32 và tự động thêm một dòng mới vào bảng tính Google Sheets.

### Bước 1: Chuẩn bị trang tính Google Sheets
1. Đăng nhập vào Google Drive của bạn.
2. Tạo một Google Spreadsheet mới, đặt tên: `He_Thong_Diem_Danh_Sinh_Vien`.
3. Đổi tên Sheet đầu tiên từ `Trang tính1` thành `DiemDanh`.

### Bước 2: Dán mã nguồn Apps Script
1. Trên thanh công cụ Google Sheets, click menu **Tiện ích mở rộng (Extensions)** -> chọn **Apps Script**.
2. Xóa toàn bộ đoạn code mặc định `function myFunction() {...}`.
3. Mở file [GoogleAppsScript.js](file:///c:/Users/Public/Documents/Altium/08052026/Cham_Cong_2/ChamCong_ESP32/GoogleAppsScript.js) đã tạo trong dự án này, copy toàn bộ nội dung và dán vào cửa sổ soạn thảo.
4. Bấm tổ hợp phím `Ctrl + S` (hoặc icon Đĩa mềm) để Lưu dự án.

### Bước 3: Triển khai Web App (Deploy)
1. Ở góc trên bên phải, bấm vào nút màu xanh **Triển khai (Deploy)** -> chọn **Tùy chọn triển khai mới (New deployment)**.
2. Bấm vào biểu tượng bánh răng ⚙ cạnh "Chọn loại", chọn **Ứng dụng web (Web app)**.
3. Điền các trường thông tin:
   - **Mô tả (Description)**: `ESP32 Attendance API v1.0`
   - **Thực thi dưới dạng (Execute as)**: `Tôi (Me - your_email@gmail.com)`
   - **Ai có quyền truy cập (Who has access)**: **`Bất kỳ ai (Anyone)`** *(ĐÂY LÀ ĐIỀU KIỆN QUAN TRỌNG NHẤT để ESP32 có thể gửi dữ liệu không cần token bảo mật phức tạp)*.
4. Bấm nút **Triển khai (Deploy)**.
5. Google sẽ hiện hộp thoại yêu cầu cấp quyền: Bấm **Ủy quyền truy cập (Authorize access)** -> Chọn tài khoản Google của bạn -> Bấm **Nâng cao (Advanced)** -> Bấm **Đi tới ... (Không an toàn) / Go to ... (unsafe)** -> Bấm **Cho phép (Allow)**.
6. Sao chép lại đường dẫn **URL của ứng dụng web** (có dạng `https://script.google.com/macros/s/AKfycbx.../exec`).

### Bước 4: Nhập URL vào Code ESP32
1. Mở file [config.h](file:///c:/Users/Public/Documents/Altium/08052026/Cham_Cong_2/ChamCong_ESP32/config.h).
2. Dán URL vừa copy vào hằng số:
   ```cpp
   #define GOOGLE_SCRIPT_URL "https://script.google.com/macros/s/AKfycbx_YOUR_ID/exec"
   #define WIFI_SSID         "Ten_WiFi_Cua_Ban"
   #define WIFI_PASSWORD     "Mat_Khau_WiFi"
   ```

---

## 7. CÀI ĐẶT THƯ VIỆN & NẠP CODE BẰNG ARDUINO IDE

### 7.1. Cài đặt Board ESP32 trong Arduino IDE
1. Mở Arduino IDE -> vào menu `File` -> `Preferences`.
2. Tại ô `Additional Boards Manager URLs`, thêm link sau:
   `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
3. Vào menu `Tools` -> `Board` -> `Boards Manager...`, tìm kiếm `esp32` và bấm **Install**.

### 7.2. Cài đặt các thư viện cần thiết
Vào menu `Tools` -> `Manage Libraries...` (hoặc `Ctrl + Shift + I`), tìm và cài đặt các thư viện sau:
1. **Adafruit Fingerprint Sensor Library** (bởi Adafruit)
2. **LiquidCrystal_I2C** (bởi Frank de Brabander hoặc Marco Schwartz)
3. **RTClib** (bởi Adafruit)
4. **ArduinoJson** (bởi Benoit Blanchon - **phiên bản 6.x**)
*(Các thư viện `WiFi.h`, `HTTPClient.h`, `SPI.h`, `SD.h` đã có sẵn trong gói ESP32 core).*

### 7.3. Cấu hình thông số nạp code
- Board: **DOIT ESP32 DEVKIT V1**
- Upload Speed: **921600** hoặc **115200**
- Flash Frequency: **80MHz**
- CPU Frequency: **240MHz (WiFi/BT)**
- Port: Chọn cổng COM tương ứng (ví dụ: `COM3`, `COM5`).
- Mở file [ChamCong_ESP32.ino](file:///c:/Users/Public/Documents/Altium/08052026/Cham_Cong_2/ChamCong_ESP32/ChamCong_ESP32.ino) và bấm nút **Upload (Mũi tên tròn)**.

---

## 8. HƯỚNG DẪN VẬN HÀNH HỆ THỐNG THỰC TẾ

### 8.1. Khởi động hệ thống
- Cắm nguồn Adapter 5V vào cổng sạc hoặc bật công tắc nguồn pin dự phòng.
- Màn hình LCD 1602 hiển thị dòng chữ:
  ```
  HE THONG DIEM DANH
  Khoi dong...
  ```
- Còi buzzer kêu 1 tiếng "bíp" ngắn. Màn hình tiếp tục kết nối Wi-Fi.
- Sau khi khởi tạo xong, màn hình trở về trạng thái chờ (Idle Screen):
  ```
  20/11/26 07:15:30 WF:OK
  Dat tay diem danh
  ```

### 8.2. Quy trình điểm danh thường nhật
1. Sinh viên đặt ngón tay đã đăng ký lên lăng kính cảm biến AS608.
2. Đèn quang học màu xanh hoặc đỏ của AS608 phát sáng quét bề mặt ngón tay.
3. Khi nhận diện thành công:
   - Đèn LED Xanh trên hộp thiết bị sáng lên.
   - Còi kêu 2 tiếng "bíp! bíp!" vui tươi.
   - Màn hình LCD hiển thị tên sinh viên, mã số sinh viên và trạng thái:
     ```
     Nguyen Van An
     20110001 Dung gio [OK]
     ```
   - Dữ liệu được ghi tức thì vào thẻ nhớ MicroSD và gửi thẳng lên Google Sheets.
4. Nếu sinh viên quẹt lại ngay trong vòng 15 phút:
   - Đèn LED Đỏ nhấp nháy cảnh báo.
   - Còi kêu 1 tiếng dài "biiiiiiip".
   - Màn hình LCD báo:
     ```
     Nguyen Van An
     Da diem danh roi!
     ```
   - Hệ thống từ chối ghi nhận trùng lặp.

### 8.3. Hoạt động khi mất Wi-Fi và Tự động phục hồi
- Khi phòng học mất tín hiệu Wi-Fi, màn hình hiển thị `WF:--`.
- Sinh viên vẫn điểm danh hoàn toàn bình thường!
- Kết quả hiển thị: `20110001 Dung gio [SD]`. Bản ghi được lưu an toàn vào `unsynced_queue.csv` trên thẻ nhớ MicroSD.
- Khi có Wi-Fi trở lại (hoặc người quản trị bấm nút **BTN_SYNC - D32**):
  - Thiết bị tự động nhận biết mạng Wi-Fi đã khôi phục.
  - Màn hình LCD thông báo: `Dang dong bo... Vui long cho!`.
  - ESP32 đẩy toàn bộ các bản ghi trong thẻ nhớ lên Google Sheets với nhãn `Sync from SD` (được highlight màu xanh dương nhạt trên Google Sheets).
  - Hoàn tất đồng bộ, còi phát tín hiệu thành công và xóa sạch hàng đợi.

### 8.4. Quy trình đăng ký sinh viên mới (Enroll Mode)
1. Người quản lý bấm nút **BTN_ENROLL (D34)**.
2. Thiết bị phát 1 tiếng bíp ngắn, LCD hiển thị:
   ```
   DANG KY ID: 11
   Dat tay vao L1...
   ```
3. Sinh viên đặt ngón tay lần thứ nhất.
4. LCD báo: `Lay L1 THANH CONG! Nac ngon tay ra!`.
5. Sinh viên nhấc ngón tay ra khỏi cảm biến.
6. LCD báo: `Dat lai ngon tay Xac nhan L2...`.
7. Sinh viên đặt lại đúng ngón tay đó lần thứ hai.
8. ESP32 tính toán tạo Model ghép mẫu vân tay và lưu vào bộ nhớ Flash của AS608.
9. LCD thông báo: `DANG KY OK! Luu vao ID: 11`. LED Xanh sáng và còi bíp 2 lần xác nhận.

---

## 9. XỬ LÝ SỰ CỐ THƯỜNG GẶP (TROUBLESHOOTING)

| Hiện Tượng / Lỗi | Nguyên Nhân Tiềm Ẩn | Biện Pháp Khắc Phục |
| :--- | :--- | :--- |
| **Báo lỗi: `Khong tim thay cam bien AS608`** | Dây TX và RX bị cắm ngược hoặc lỏng dây nguồn | • Đảm bảo **TX của AS608** nối vào **RX2 (GPIO16)** của ESP32.<br>• Đảm bảo **RX của AS608** nối vào **TX2 (GPIO17)** của ESP32.<br>• Kiểm tra tiếp xúc dây cắm tại header AS608. |
| **Màn hình LCD 1602 chỉ hiện hàng ô vuông đen** | Sai địa chỉ I2C hoặc chiết áp tương phản chưa chỉnh | • Dùng tuốc nơ vít xoay biến trở xanh ở lưng module I2C để chỉnh độ đậm nhạt chữ.<br>• Nạp sketch I2C Scanner để kiểm tra địa chỉ là `0x27` hay `0x3F`. |
| **Báo lỗi: `THAT BAI! Khong tim thay the nho`** | Định dạng thẻ chưa đúng hoặc chân SPI tiếp xúc kém | • Format thẻ nhớ MicroSD về định dạng **FAT32** (không dùng exFAT/NTFS).<br>• Dùng thẻ có dung lượng từ 4GB đến 32GB.<br>• Kiểm tra chân CS đã gắn đúng **GPIO5**. |
| **ESP32 gửi Google Sheets bị lỗi HTTP: -1 hoặc 302** | Google Script chưa cấp quyền Anyone hoặc thiếu cấu hình Redirect | • Trong `ChamCong_ESP32.ino` đã kích hoạt `http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS)`.<br>• Kiểm tra lại quyền Deploy Web App: Mục **"Who has access"** phải là **"Anyone"**. |
| **ESP32 thỉnh thoảng bị reset khi bật Wi-Fi** | Nguồn cấp từ cổng USB máy tính bị sụt áp dưới 4.5V khi ESP32 phát RF | • Bổ sung tụ hóa **1000µF / 16V** giữa chân VIN và GND của ESP32.<br>• Dùng Adapter nguồn 5V/2A rời chất lượng tốt. |

---

## 10. TRÌNH TƯƠNG TÁC SƠ ĐỒ MẠCH (HTML INTERACTIVE VIEWER)
Để xem sơ đồ nguyên lý trực quan, animated dòng tín hiệu, bảng tra cứu pin tương tác và giả lập điểm danh:
👉 Mở file [he_thong_diem_danh_mach_nguyen_ly.html](file:///c:/Users/Public/Documents/Altium/08052026/Cham_Cong_2/he_thong_diem_danh_mach_nguyen_ly.html) bằng bất kỳ trình duyệt web nào (Chrome, Edge, Firefox).

