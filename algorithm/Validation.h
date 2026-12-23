#ifndef VALIDATION_H
#define VALIDATION_H

#include <string>
#include <cctype>

using namespace std;

// 1. Thuật toán kiểm tra ràng buộc SĐT chuẩn Việt Nam (10 chữ số, đầu 03, 05, 07, 08, 09)
inline bool ValidateVietnamPhone(const string &p) {
    if (p.length() != 10 || p[0] != '0')
        return false;
    if (p[1] != '3' && p[1] != '5' && p[1] != '7' && p[1] != '8' && p[1] != '9')
        return false;
    for (char c : p) {
        if (!isdigit((unsigned char)c))
            return false;
    }
    return true;
}

// 2. Thuật toán lọc chuỗi chỉ giữ lại chữ số ngay khi gõ bàn phím (Real-time Input Sanitizer)
inline void FilterDigitsOnly(char *buffer, int maxDigits = 10) {
    int writeIdx = 0;
    for (int i = 0; buffer[i] != '\0'; i++) {
        if (isdigit((unsigned char)buffer[i]) && writeIdx < maxDigits) {
            buffer[writeIdx++] = buffer[i];
        }
    }
    buffer[writeIdx] = '\0';
}

#include "DateCalculation.h"
#include <string>

namespace InputRules {
inline bool money(const std::string &s, long long &value) {
    if (s.empty() || s.size() > 12)
        return false;
    long long result = 0;
    for (char c : s) {
        if (c < '0' || c > '9')
            return false;
        result = result * 10 + (c - '0');
    }
    value = result;
    return value > 0;
}

inline bool date(const std::string &s, int &d, int &m, int &y) {
    if (s.size() != 10 || s[2] != '/' || s[5] != '/')
        return false;
    for (int i = 0; i < 10; ++i) {
        if (i == 2 || i == 5)
            continue;
        if (s[i] < '0' || s[i] > '9')
            return false;
    }
    d = std::stoi(s.substr(0, 2));
    m = std::stoi(s.substr(3, 2));
    y = std::stoi(s.substr(6, 4));
    return y >= 1900 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= GetDaysInMonthAlgo(m, y);
}

inline int minutes(const std::string &s) {
    if (s.size() != 5 || s[2] != ':')
        return -1;
    for (int i = 0; i < 5; ++i) {
        if (i == 2)
            continue;
        if (s[i] < '0' || s[i] > '9')
            return -1;
    }
    int h = std::stoi(s.substr(0, 2));
    int m = std::stoi(s.substr(3, 2));
    if (h < 5 || h > 23 || m > 59)
        return -1;
    return h * 60 + m;
}

inline bool slot(const std::string &s) {
    if (s.size() != 13 || s.substr(5, 3) != " - ")
        return false;
    int start = minutes(s.substr(0, 5));
    int end = minutes(s.substr(8, 5));
    return start >= 0 && end > start;
}
} // namespace InputRules

namespace InputRules {
inline bool text(const std::string &v) {
    if (v.size() > 63 || v.find_first_not_of(" ") == std::string::npos)
        return false;
    for (unsigned char c : v)
        if (c < ' ' || c == '|' || c == 127)
            return false;
    return true;
}
inline bool quantity(const std::string &v) {
    long long n;
    return v.size() <= 6 && money(v, n);
}
inline bool room(const std::string &s) {
    return s == "Phòng Yoga" || s == "Phòng Group X" || s == "Khu Kickboxing" || s == "Khu Cardio" ||
           s == "Khu Tạ Tự Do";
}
inline bool status(const std::string &s) {
    return s == "Sắp diễn ra" || s == "Đang diễn ra" || s == "Đã kết thúc" || s == "Đã hủy";
}
} // namespace InputRules

#endif
