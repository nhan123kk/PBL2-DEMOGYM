#ifndef DATE_CALCULATION_H
#define DATE_CALCULATION_H

#include <string>
#include <ctime>
#include <cstdio>

using namespace std;

// 1. Thuật toán kiểm tra năm nhuận
inline bool IsLeapYearAlgo(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// 2. Thuật toán trả về số ngày tối đa trong một tháng bất kỳ
inline int GetDaysInMonthAlgo(int month, int year) {
    int daysInMonth[] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month < 1 || month > 12) return 30;
    if (month == 2 && IsLeapYearAlgo(year)) return 29;
    return daysInMonth[month];
}

// 3. Thuật toán tính thứ trong tuần (0 = Thứ 2, ..., 6 = Chủ Nhật)
inline int GetDayOfWeekAlgo(int d, int m, int y) {
    tm time_in = {};
    time_in.tm_year = y - 1900;
    time_in.tm_mon = m - 1;
    time_in.tm_mday = d;
    mktime(&time_in);
    return (time_in.tm_wday + 6) % 7;
}

// 4. Lấy ngày hiện tại của hệ thống dạng DD/MM/YYYY
inline string GetTodayDateString() {
    time_t t = time(0);
    tm* now = localtime(&t);
    char buf[20];
    snprintf(buf, sizeof(buf), "%02d/%02d/%04d", now->tm_mday, now->tm_mon + 1, now->tm_year + 1900);
    return string(buf);
}

// 5. Thuật toán cộng chu kỳ tháng vào ngày bắt đầu (xử lý tràn tháng & năm nhuận)
inline string AddMonthsToDate(const string& dateStr, int months) {
    int d = 1, m = 1, y = 2026;
    if (sscanf(dateStr.c_str(), "%d/%d/%d", &d, &m, &y) != 3) {
        return GetTodayDateString();
    }
    m += months;
    while (m > 12) {
        m -= 12;
        y += 1;
    }
    int maxDays = GetDaysInMonthAlgo(m, y);
    if (d > maxDays) d = maxDays;

    char buf[20];
    snprintf(buf, sizeof(buf), "%02d/%02d/%04d", d, m, y);
    return string(buf);
}

// 6. Thuật toán tính số ngày còn lại bằng Epoch Time (mktime & difftime)
inline int CalculateRemainingDays(const string& endDateStr) {
    int d = 0, m = 0, y = 0;
    if (sscanf(endDateStr.c_str(), "%d/%d/%d", &d, &m, &y) != 3) return 0;

    time_t t = time(0);
    tm todayTm = *localtime(&t);
    todayTm.tm_hour = 0; todayTm.tm_min = 0; todayTm.tm_sec = 0;

    tm endTm = {0};
    endTm.tm_mday = d;
    endTm.tm_mon = m - 1;
    endTm.tm_year = y - 1900;

    return (int)(difftime(mktime(&endTm), mktime(&todayTm)) / 86400.0);
}

#endif