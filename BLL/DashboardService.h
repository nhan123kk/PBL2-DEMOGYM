#ifndef DASHBOARD_SERVICE_H
#define DASHBOARD_SERVICE_H

#include "Member.h"
#include <string>

struct DashboardSummary {
    int totalMembers = 0;
    int totalEquipment = 0;
    int activeEquipment = 0;
    double totalRevenue = 0.0;
    std::string shortRevenueText = "0";
};

class DashboardService {
public:
    static DashboardSummary GetSummary(const GymList<Member>& memberList,
                                       const GymList<Equipment>& eqList,
                                       const GymList<PaymentRecord>& payList);
    static GymList<int> GetTodayClasses(const GymList<GymClass>& classList,
                                        const std::string& todayStr,
                                        int maxCount = 3);
};

#endif