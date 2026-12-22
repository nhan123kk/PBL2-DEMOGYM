#ifndef VALIDATION_H
#define VALIDATION_H

#include <string>
#include <cctype>

using namespace std;

// 1. Thuật toán kiểm tra ràng buộc SĐT chuẩn Việt Nam (10 chữ số, đầu 03, 05, 07, 08, 09)
inline bool ValidateVietnamPhone(const string& p) {
    if (p.length() != 10 || p[0] != '0') return false;
    if (p[1] != '3' && p[1] != '5' && p[1] != '7' && p[1] != '8' && p[1] != '9') return false;
    for (char c : p) {
        if (!isdigit((unsigned char)c)) return false;
    }
    return true;
}

// 2. Thuật toán lọc chuỗi chỉ giữ lại chữ số ngay khi gõ bàn phím (Real-time Input Sanitizer)
inline void FilterDigitsOnly(char* buffer, int maxDigits = 10) {
    int writeIdx = 0;
    for (int i = 0; buffer[i] != '\0'; i++) {
        if (isdigit((unsigned char)buffer[i]) && writeIdx < maxDigits) {
            buffer[writeIdx++] = buffer[i];
        }
    }
    buffer[writeIdx] = '\0';
}

#endif