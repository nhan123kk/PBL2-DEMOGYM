#include "DashboardService.h"
#include <cstdio>

DashboardSummary DashboardService::GetSummary(const GymList<Member>& memberList,
                                              const GymList<Equipment>& eqList,
                                              const GymList<PaymentRecord>& payList) {
    DashboardSummary s;
    s.totalMembers = memberList.size();
    s.totalEquipment = eqList.size();

    for (int i = 0; i < eqList.size(); i++) {
        if (eqList[i].getStatus() == "Hoạt động" || eqList[i].getStatus() == "Đang hoạt động")
            s.activeEquipment++;
    }
    for (int i = 0; i < payList.size(); i++) {
        s.totalRevenue += payList[i].getAmount();
    }

    char revStr[32];
    if (s.totalRevenue >= 1000000) snprintf(revStr, sizeof(revStr), "%.1fM", s.totalRevenue / 1000000.0);
    else if (s.totalRevenue > 0) snprintf(revStr, sizeof(revStr), "%.0fK", s.totalRevenue / 1000.0);
    else snprintf(revStr, sizeof(revStr), "0");
    s.shortRevenueText = std::string(revStr);

    return s;
}

GymList<int> DashboardService::GetTodayClasses(const GymList<GymClass>& classList,
                                               const std::string& todayStr,
                                               int maxCount) {
    GymList<int> result;
    for (int i = 0; i < classList.size() && result.size() < maxCount; i++) {
        if (ExtractDatePartAlgo(classList[i].getTimeSlot()) == todayStr) {
            result.push_back(i);
        }
    }
    return result;
}