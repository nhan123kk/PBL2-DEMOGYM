#ifndef AUTO_ID_AND_CASCADE_H
#define AUTO_ID_AND_CASCADE_H

#include <string>
#include <cctype>
#include <cstdio>
#include <ctime>
#include <algorithm>
#include "DynamicArray.h"

using namespace std;

// BỔ SUNG: Thuật toán Tổng quát tự động sinh Mã ID tăng dần cho mọi đối tượng
template <class EntityType>
inline string GenerateNextEntityIdAlgo(const GymList<EntityType>& list, const char* prefix = "HV", int digits = 3) {
    int maxIdNum = 0;
    for (int i = 0; i < list.size(); i++) {
        string numStr = "";
        for (char c : list[i].getId()) {
            if (isdigit((unsigned char)c)) numStr += c;
        }
        if (!numStr.empty()) maxIdNum = max(maxIdNum, stoi(numStr));
    }
    char fmt[16], buf[32];
    snprintf(fmt, sizeof(fmt), "%%s%%0%dd", digits);
    snprintf(buf, sizeof(buf), fmt, prefix, maxIdNum + 1);
    return string(buf);
}

template <class MemberType>
inline string GenerateNextMemberIdAlgo(const GymList<MemberType>& memberList) {
    return GenerateNextEntityIdAlgo(memberList, "HV", 3);
}

// BỔ SUNG: Sinh mã cho Thiết bị
template <class EquipmentType>
inline string GenerateNextEquipmentIdAlgo(const GymList<EquipmentType>& eqList) {
    return GenerateNextEntityIdAlgo(eqList, "TB", 3);
}

template <class PaymentType>
inline string GenerateNextPaymentIdAlgo(const GymList<PaymentType>& payList) {
    int maxIdNum = 0;
    for (int i = 0; i < payList.size(); i++) {
        string numStr = "";
        for (char c : payList[i].getPaymentId()) {
            if (isdigit((unsigned char)c)) numStr += c;
        }
        if (!numStr.empty()) maxIdNum = max(maxIdNum, stoi(numStr));
    }
    char buf[32];
    snprintf(buf, sizeof(buf), "GD%04d", maxIdNum + 1);
    return string(buf);
}

inline double GetPlanPriceAlgo(const string& plan) {
    if (plan == "Basic 1 Thang") return 300000.0;
    if (plan == "Basic 3 Thang") return 800000.0;
    if (plan == "VIP 6 Thang") return 1500000.0;
    if (plan == "VIP 12 Thang") return 2500000.0;
    return 0.0;
}

template <class PaymentType>
inline void CascadeDeleteUnpaidInvoicesAlgo(GymList<PaymentType>& payList, const string& memberName, bool onlyLatest = false) {
    for (int i = payList.size() - 1; i >= 0; i--) {
        if (payList[i].getMemberId() == memberName && payList[i].getStatus() == "Chua thanh toan") {
            payList.erase(i);
            if (onlyLatest) break;
        }
    }
}

template <class PaymentType>
inline void CascadeUpdateInvoicesAlgo(GymList<PaymentType>& payList, const string& oldName, const string& newName, const string& newPlan) {
    for (int i = 0; i < payList.size(); i++) {
        if (payList[i].getMemberId() == oldName) {
            payList[i] = PaymentType(payList[i].getPaymentId(), newName, payList[i].getAmount(), payList[i].getDate(), payList[i].getStatus());
        }
    }
    for (int i = payList.size() - 1; i >= 0; i--) {
        if (payList[i].getMemberId() == newName && payList[i].getStatus() == "Chua thanh toan") {
            payList[i] = PaymentType(payList[i].getPaymentId(), newName, GetPlanPriceAlgo(newPlan), payList[i].getDate(), payList[i].getStatus());
            break;
        }
    }
}

// BỔ SUNG: Thuật toán Tổng hợp Doanh thu
struct RevenueStats {
    double revToday = 0, revMonth = 0, revYear = 0, revTotal = 0;
};

template <class PaymentType>
inline RevenueStats CalculateRevenueStatsAlgo(const GymList<PaymentType>& payList) {
    RevenueStats stats;
    time_t t = time(0);
    tm* now = localtime(&t);
    int curDay = now->tm_mday, curMonth = now->tm_mon + 1, curYear = now->tm_year + 1900;

    for (int i = 0; i < payList.size(); i++) {
        string st = payList[i].getStatus();
        if (st == "Da thanh toan" || st == "Đã thanh toán") {
            double amt = payList[i].getAmount();
            stats.revTotal += amt;

            int d = 0, m = 0, y = 0;
            if (sscanf(payList[i].getDate().c_str(), "%d/%d/%d", &d, &m, &y) == 3 && y == curYear) {
                stats.revYear += amt;
                if (m == curMonth) {
                    stats.revMonth += amt;
                    if (d == curDay) stats.revToday += amt;
                }
            }
        }
    }
    return stats;
}

#endif