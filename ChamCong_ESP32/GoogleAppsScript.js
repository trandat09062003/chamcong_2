/**
 * =========================================================================================
 * GOOGLE APPS SCRIPT: HỆ THỐNG ĐIỂM DANH SINH VIÊN BẰNG VÂN TAY (ESP32)
 * File: GoogleAppsScript.js
 * 
 * HƯỚNG DẪN TRIỂN KHAI:
 * 1. Mở Google Drive -> Tạo một bảng tính mới: "He_Thong_Diem_Danh_Sinh_Vien"
 * 2. Đổi tên trang tính đầu tiên thành: "DiemDanh"
 * 3. Vào menu: Tiện ích mở rộng (Extensions) -> Apps Script
 * 4. Xóa toàn bộ mã mặc định và dán toàn bộ nội dung file này vào.
 * 5. Bấm icon Đĩa mềm (Lưu / Save project).
 * 6. Bấm nút "Triển khai" (Deploy) -> "Tùy chọn triển khai mới" (New deployment).
 * 7. Chọn loại triển khai: "Ứng dụng web" (Web App).
 *    - Mô tả: "ESP32 Fingerprint Attendance API v1.0"
 *    - Thực thi dưới dạng (Execute as): "Tôi" (Me - địa chỉ gmail của bạn)
 *    - Ai có quyền truy cập (Who has access): "Bất kỳ ai" (Anyone) -> RẤT QUAN TRỌNG!
 * 8. Bấm "Triển khai" (Deploy) -> Cấp quyền truy cập tài khoản Google của bạn -> Bấm Advanced -> Go to ... (unsafe) -> Allow.
 * 9. Copy URL ứng dụng web (có dạng: https://script.google.com/macros/s/AKfycb.../exec)
 * 10. Dán URL này vào biến GOOGLE_SCRIPT_URL trong file config.h của ESP32.
 * =========================================================================================
 */

function doGet(e) {
  return ContentService.createTextOutput("ESP32 Fingerprint Attendance Webhook is ACTIVE and READY!")
                       .setMimeType(ContentService.MimeType.TEXT);
}

function doPost(e) {
  var lock = LockService.getScriptLock();
  // Khóa tối đa 10 giây để tránh xung đột ghi đè đồng thời nhiều bản ghi
  lock.tryLock(10000);

  try {
    var sheetName = "Danh_Sach";
    var ss = SpreadsheetApp.getActiveSpreadsheet();
    var sheet = ss.getSheetByName(sheetName);

    // Nếu chưa có trang tính "DiemDanh", tự động tạo mới và định dạng Header
    if (!sheet) {
      sheet = ss.insertSheet(sheetName);
      initSheetHeader(sheet);
    } else if (sheet.getLastRow() === 0) {
      initSheetHeader(sheet);
    }

    // Đọc dữ liệu JSON gửi từ ESP32
    var postData;
    if (e.postData && e.postData.contents) {
      postData = JSON.parse(e.postData.contents);
    } else {
      // Hỗ trợ cả trường hợp gửi form parameter
      postData = e.parameter;
    }

    var fingerId = postData.finger_id || "N/A";
    var mssv     = postData.mssv      || "N/A";
    var fullName = postData.name      || "Chua Dang Ky";
    var className= postData.class_name|| "DTVT-K18";
    var timeStr  = postData.timestamp  || Utilities.formatDate(new Date(), "GMT+7", "yyyy-MM-dd HH:mm:ss");
    var status   = postData.status    || "Dung gio";
    var syncMode = postData.sync_mode || "Direct WiFi"; // "Direct WiFi" hoặc "Sync from SD"

    // Tính số thứ tự (STT)
    var nextRow = sheet.getLastRow() + 1;
    var stt = nextRow - 1;

    // Ghi hàng dữ liệu vào Google Sheets
    var rowData = [
      stt,
      fingerId,
      "'" + mssv,      // Thêm dấu ' để giữ nguyên định dạng chuỗi không bị mất số 0
      fullName,
      className,
      timeStr,
      syncMode,
      new Date()       // Mốc thời gian Google Sheet nhận được
    ];

    sheet.appendRow(rowData);

    // Định dạng màu sắc trực quan cho dòng mới thêm
    var range = sheet.getRange(nextRow, 1, 1, rowData.length);
    range.setHorizontalAlignment("center");
    sheet.getRange(nextRow, 4).setHorizontalAlignment("left"); // Căn trái Họ và tên

    // Đổi màu theo trạng thái
    if (status.indexOf("Dung gio") !== -1) {
      sheet.getRange(nextRow, 7).setBackground("#d4edda").setFontColor("#155724"); // Xanh lá
    } else if (status.indexOf("Di tre") !== -1) {
      sheet.getRange(nextRow, 7).setBackground("#fff3cd").setFontColor("#856404"); // Vàng cam
    } else {
      sheet.getRange(nextRow, 7).setBackground("#e2e3e5").setFontColor("#383d41");
    }

    // Đổi màu nếu là dữ liệu đồng bộ bù ngoại tuyến
    if (syncMode.indexOf("Sync from SD") !== -1) {
      sheet.getRange(nextRow, 8).setBackground("#cce5ff").setFontColor("#004085"); // Xanh dương nhạt
    }

    // Trả về JSON thành công cho ESP32
    var response = {
      "result": "success",
      "row": nextRow,
      "mssv": mssv,
      "name": fullName,
      "message": "Diem danh da duoc ghi nhan vao Google Sheet!"
    };

    return ContentService.createTextOutput(JSON.stringify(response))
                         .setMimeType(ContentService.MimeType.JSON);

  } catch (error) {
    var errorResponse = {
      "result": "error",
      "message": error.toString()
    };
    return ContentService.createTextOutput(JSON.stringify(errorResponse))
                         .setMimeType(ContentService.MimeType.JSON);
  } finally {
    lock.releaseLock();
  }
}

/**
 * Hàm khởi tạo Tiêu đề cột và định dạng giao diện Google Sheets chuyên nghiệp
 */
function initSheetHeader(sheet) {
  var headers = [
    "STT", 
    "Finger ID", 
    "Mã Số Sinh Viên (MSSV)", 
    "Họ và Tên Sinh Viên", 
    "Lớp Học", 
    "Thời Gian Quét (RTC)", 
    "Phương Thức Ghi Nhận", 
    "Thời Gian Server Nhận"
  ];

  sheet.appendRow(headers);
  var headerRange = sheet.getRange(1, 1, 1, headers.length);
  headerRange.setFontWeight("bold");
  headerRange.setBackground("#1a73e8"); // Xanh thương hiệu Google
  headerRange.setFontColor("#ffffff");
  headerRange.setHorizontalAlignment("center");
  headerRange.setVerticalAlignment("middle");
  sheet.setRowHeight(1, 35);

  // Đặt độ rộng các cột
  sheet.setColumnWidth(1, 50);   // STT
  sheet.setColumnWidth(2, 90);   // Finger ID
  sheet.setColumnWidth(3, 140);  // MSSV
  sheet.setColumnWidth(4, 220);  // Họ và tên
  sheet.setColumnWidth(5, 110);  // Lớp
  sheet.setColumnWidth(6, 170);  // Thời gian RTC
  sheet.setColumnWidth(7, 140);  // Trạng thái
  sheet.setColumnWidth(8, 150);  // Phương thức
  sheet.setColumnWidth(9, 170);  // Thời gian Server

  // Đóng băng dòng đầu tiên
  sheet.setFrozenRows(1);
}

