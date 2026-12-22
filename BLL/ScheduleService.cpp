#include "ScheduleService.h"
#include <cstdio>

std::string ScheduleService::FormatDate(int d, int m, int y) {
    char buf[16];
    snprintf(buf, sizeof(buf), "%02d/%02d/%04d", d, m, y);
    return std::string(buf);
}

void ScheduleService::StepDate(int& day, int& month, int& year, int offset) {
    day += offset;
    while (day > GetDaysInMonthAlgo(month, year)) {
        day -= GetDaysInMonthAlgo(month, year);
        if (++month > 12) { month = 1; year++; }
    }
    while (day < 1) {
        if (--month < 1) { month = 12; year--; }
        day += GetDaysInMonthAlgo(month, year);
    }
}

bool ScheduleService::HasClassOnDate(const GymList<GymClass>& schList, const std::string& dateStr) {
    for (int i = 0; i < schList.size(); i++) {
        if (ExtractDatePartAlgo(schList[i].getTimeSlot()) == dateStr) return true;
    }
    return false;
}

GymList<int> ScheduleService::GetClassesByDate(const GymList<GymClass>& schList, const std::string& dateStr) {
    GymList<int> indices;
    for (int i = 0; i < schList.size(); i++) {
        if (ExtractDatePartAlgo(schList[i].getTimeSlot()) == dateStr) indices.push_back(i);
    }
    return indices;
}

ServiceResult ScheduleService::SaveClass(GymList<GymClass>& schList, bool isEdit, int index,
                                         const std::string& dateStr, const std::string& timeStr,
                                         const std::string& className, const std::string& trainer,
                                         const std::string& room, const std::string& status,
                                         int& outDay, int& outMonth, int& outYear) {
    int d = 0, m = 0, y = 0;
    if (dateStr.empty() || timeStr.empty() || className.empty())
        return { false, "Vui lòng nhập đủ thông tin!" };
    if (sscanf(dateStr.c_str(), "%d/%d/%d", &d, &m, &y) != 3 ||
        m < 1 || m > 12 || d < 1 || d > GetDaysInMonthAlgo(m, y))
        return { false, "Ngày không hợp lệ (VD: 08/11/2026)!" };

    std::string combined = FormatDate(d, m, y) + "#" + timeStr;
    GymClass newCls(combined, className, trainer, room, status);

    if (isEdit && index >= 0 && index < schList.size()) {
        schList.erase(index);
        schList.insert(index, newCls);
    } else {
        schList.push_back(newCls);
    }
    outDay = d; outMonth = m; outYear = y;
    schList.saveToFile("data/schedule.txt");
    return { true, "Lưu lịch tập thành công!" };
}

void ScheduleService::DeleteClass(GymList<GymClass>& schList, int index) {
    if (index < 0 || index >= schList.size()) return;
    schList.erase(index);
    schList.saveToFile("data/schedule.txt");
}