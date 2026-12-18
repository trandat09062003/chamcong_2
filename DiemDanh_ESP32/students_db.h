#ifndef STUDENTS_DB_H
#define STUDENTS_DB_H

#include <Arduino.h>

struct StudentInfo {
  uint16_t fingerId;
  char mssv[15];
  char fullName[35];
  char className[15];
  unsigned long lastTime;
};

static StudentInfo studentDatabase[1] = { { 0, "", "", "", 0 } };
const int TOTAL_REGISTERED_STUDENTS = 0;

inline StudentInfo* getStudentById(uint16_t id) {
  return nullptr;
}

inline bool isDuplicateAttendance(StudentInfo* student, unsigned long intervalMs) {
  return false;
}

inline void updateStudentAttendanceTime(StudentInfo* student) {
}

#endif

