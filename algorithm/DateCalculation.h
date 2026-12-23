#ifndef DATE_CALCULATION_H
#define DATE_CALCULATION_H

#include <string>
#include <ctime>
#include <cstdio>

using namespace std;

// 1. Thuật toán kiểm tra năm nhuận
inline bool IsLeapYearAlgo(int year) { return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0); }

// 2. Thuật toán trả về số ngày tối đa trong một tháng bất kỳ
inline int GetDaysInMonthAlgo(int month, int year) {
    int daysInMonth[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12)
        return 30;
    if (month == 2 && IsLeapYearAlgo(year))
        return 29;
    return daysInMonth[month];
}

// Số thứ tự ngày Gregorius, độc lập múi giờ và giới hạn mktime.
inline int DayNumber(int d, int m, int y) {
    int prev = y - 1;
    int n = 365 * prev + prev / 4 - prev / 100 + prev / 400 + d;
    for (int k = 1; k < m; k++)
        n += GetDaysInMonthAlgo(k, y);
    return n;
}
inline int GetDayOfWeekAlgo(int d, int m, int y) { return (DayNumber(d, m, y) - 1) % 7; }
// 4. Lấy ngày hiện tại của hệ thống dạng DD/MM/YYYY
inline string GetTodayDateString() {
    time_t t = time(0);
    tm *now = localtime(&t);
    char buf[40];
    if (now == nullptr || strftime(buf, sizeof(buf), "%d/%m/%Y", now) == 0)
        return "";
    return string(buf);
}

// 5. Thuật toán cộng chu kỳ tháng vào ngày bắt đầu (xử lý tràn tháng & năm nhuận)
inline string AddMonthsToDate(const string &dateStr, int months) {
    int d = 0, m = 0, y = 0;
    if (dateStr.size() != 10 || sscanf(dateStr.c_str(), "%2d/%2d/%4d", &d, &m, &y) != 3 || y < 1900) {
        return "";
    }
    if (m < 1 || m > 12 || months < 0 || months > 1200 || d < 1 || d > GetDaysInMonthAlgo(m, y))
        return "";
    m += months;
    while (m > 12) {
        m -= 12;
        y += 1;
    }
    if (y > 9999)
        return "";
    int maxDays = GetDaysInMonthAlgo(m, y);
    if (d > maxDays)
        d = maxDays;

    char buf[20];
    snprintf(buf, sizeof(buf), "%02d/%02d/%04d", d, m, y);
    return string(buf);
}

inline int CalculateRemainingDays(const string &date) {
    int d, m, y;
    if (sscanf(date.c_str(), "%2d/%2d/%4d", &d, &m, &y) != 3 || m < 1 || m > 12)
        return 0;
    time_t now = time(nullptr);
    tm today = *localtime(&now);
    return DayNumber(d, m, y) - DayNumber(today.tm_mday, today.tm_mon + 1, today.tm_year + 1900);
}
#endif
