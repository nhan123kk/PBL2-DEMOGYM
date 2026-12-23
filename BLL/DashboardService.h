#ifndef DASHBOARD_SERVICE_H
#define DASHBOARD_SERVICE_H

#include "../Models/GymModels.h"
#include <string>

struct DashboardSummary {
    int monthly[6] = {0}; // Tháng hiện tại ở vị trí số 5.
    int active=0, expiring=0, expired=0, waiting=0, maintenance=0;
    long long monthRevenue=0, previousRevenue=0;
    string labels[6];
    int totalMembers = 0;
    int totalEquipment = 0;
    int activeEquipment = 0;
    long long totalRevenue = 0;
    std::string shortRevenueText = "0";
};

class DashboardService {
  public:
    static DashboardSummary GetSummary(const GymList<Member> &memberList,
                                       const GymList<Equipment> &eqList,
                                       const GymList<PaymentRecord> &payList);
    static GymList<int> GetTodayClasses(const GymList<GymClass> &classList, const std::string &todayStr,
                                        int maxCount = 3);
};

#endif