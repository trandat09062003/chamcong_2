/**
 * =========================================================================================
 * DỰ ÁN: HỆ THỐNG ĐIỂM DANH SINH VIÊN BẰNG VÂN TAY
 * Quản lý danh sách sinh viên và cơ chế chống điểm danh trùng
 * File: students_db.h
 * =========================================================================================
 */

#ifndef STUDENTS_DB_H
#define STUDENTS_DB_H

#include <Arduino.h>

// Cấu trúc dữ liệu thông tin sinh viên
struct StudentInfo {
  uint16_t fingerId;       // ID lưu trong cảm biến vân tay AS608 (1 - 127)
  char mssv[15];           // Mã số sinh viên
  char fullName[35];       // Họ và tên
  char className[15];      // Lớp sinh hoạt
  unsigned long lastTime;  // Mốc millis() của lần điểm danh gần nhất (chống trùng)
};

// Cơ sở dữ liệu sinh viên mẫu (Tương ứng với các Fingerprint ID được đăng ký trên AS608)
// Có thể mở rộng lên đến 127 sinh viên hoặc đọc từ file students.csv trên thẻ nhớ SD
static StudentInfo studentDatabase[] = {
  { 1, "20110001", "Ha Ngoc Quan",        "DTVT-K18", 0 }
};

const int TOTAL_REGISTERED_STUDENTS = sizeof(studentDatabase) / sizeof(studentDatabase[0]);

/**
 * Tìm kiếm thông tin sinh viên theo Fingerprint ID
 */
inline StudentInfo* getStudentById(uint16_t id) {
  for (int i = 0; i < TOTAL_REGISTERED_STUDENTS; i++) {
    if (studentDatabase[i].fingerId == id) {
      return &studentDatabase[i];
    }
  }
  return nullptr; // Trả về null nếu không tìm thấy trong danh sách đã gán
}

/**
 * Kiểm tra xem sinh viên có bị quét trùng lặp trong khoảng thời gian cấm hay không
 * @param student Con trỏ tới cấu trúc sinh viên
 * @param intervalMs Khoảng thời gian chống trùng (ms)
 * @return true nếu bị trùng lặp, false nếu hợp lệ
 */
inline bool isDuplicateAttendance(StudentInfo* student, unsigned long intervalMs) {
  if (student == nullptr) return false;
  unsigned long currentMillis = millis();

  // Kiểm tra nếu lần điểm danh trước chưa qua khoảng thời gian chống trùng
  if (student->lastTime > 0 && (currentMillis - student->lastTime < intervalMs)) {
    return true; // Bị trùng lặp
  }
  return false;
}

/**
 * Cập nhật mốc thời gian điểm danh mới nhất cho sinh viên
 */
inline void updateStudentAttendanceTime(StudentInfo* student) {
  if (student != nullptr) {
    student->lastTime = millis();
  }
}

#endif // STUDENTS_DB_H

