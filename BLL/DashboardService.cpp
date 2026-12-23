#include "../algorithm/Validation.h"
#include "ScheduleService.h"
#include "AccountManager.h"
#include "PaymentService.h"
#include "DashboardService.h"
#include <cstdio>
#include "MemberService.h"
#include "../DAL/FileLoader.h"

DashboardSummary DashboardService::GetSummary(const GymList<Member> &memberList,
                                              const GymList<Equipment> &eqList,
                                              const GymList<PaymentRecord> &payList) {
    RequireAccess();
    DashboardSummary s;
    s.totalMembers = memberList.size();

    for (int i = 0; i < eqList.size(); i++) {
        int count = stoi(eqList[i].getQuantity());
        s.totalEquipment += count;
        if (eqList[i].getStatus()=="Cần bảo trì") s.maintenance+=count;
        if (eqList[i].getStatus() == "Hoạt động" || eqList[i].getStatus() == "Đang hoạt động")
            s.activeEquipment += count;
    }
    if (IsAdmin())
        s.totalRevenue = PaymentService::GetRevenueStats(payList).revTotal;

    int d, m, y;
    if (InputRules::date(GetTodayDateString(), d, m, y)) {
        for (const Member &member : memberList) {
            switch (MemberService::GetStatus(member)) {
                case MemberStatus::Active: s.active++; break;
                case MemberStatus::AlmostExpired: s.expiring++; break;
                case MemberStatus::Expired: s.expired++; break;
                case MemberStatus::Pending: s.waiting++; break;
            }
        }
        for (int i=0;i<6;i++) {
            int month = y*12+m-1-5+i;
            s.labels[i]=to_string(month%12+1)+"/"+to_string(month/12%100);
        }
        if (IsAdmin()) {
            for (const PaymentRecord &bill:payList) {
                int day,month,year;
                if (!bill.paid() || !InputRules::date(bill.getDate(),day,month,year)) continue;
                int age=(y-year)*12+m-month;
                if (age==0) s.monthRevenue+=bill.getAmount();
                if (age==1) s.previousRevenue+=bill.getAmount();
            }
        }
        for (const string &date : RegistrationDates(memberList)) {
            int dd, mm, yy;
            if (!InputRules::date(date, dd, mm, yy))
                continue;
            int ago = (y - yy) * 12 + m - mm;
            if (ago >= 0 && ago < 6)
                ++s.monthly[5 - ago];
        }
    }
    if (!IsAdmin()) {
        s.shortRevenueText = "****";
        return s;
    }
    char revStr[32];
    if (s.totalRevenue >= 1000000)
        snprintf(revStr, sizeof(revStr), "%.1fM", s.totalRevenue / 1000000.0);
    else if (s.totalRevenue >= 1000)
        snprintf(revStr, sizeof(revStr), "%.0fK", s.totalRevenue / 1000.0);
    else
        snprintf(revStr, sizeof(revStr), "%lld", s.totalRevenue);
    s.shortRevenueText = std::string(revStr);

    return s;
}

GymList<int> DashboardService::GetTodayClasses(const GymList<GymClass> &classList,
                                               const std::string &todayStr, int maxCount) {
    GymList<int> sorted = ScheduleService::GetClassesByDate(classList, todayStr);
    GymList<int> result;
    for (int j = 0; j < sorted.size() && result.size() < maxCount; j++) {
        int i = sorted[j];
        if (classList[i].getStatus() != "Đã hủy")
            result.push_back(i);
    }
    return result;
}
