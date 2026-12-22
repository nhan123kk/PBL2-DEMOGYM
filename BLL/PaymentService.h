#ifndef PAYMENT_SERVICE_H
#define PAYMENT_SERVICE_H

#include "Member.h"
#include "ServiceResult.h"
#include <string>

class PaymentService {
public:
    static std::string GenerateNextId(const GymList<PaymentRecord>& payList);
    static GymList<int> SearchPayments(const GymList<PaymentRecord>& payList, const std::string& keyword);
    static RevenueStats GetRevenueStats(const GymList<PaymentRecord>& payList);
    static std::string GetMemberPlan(const GymList<Member>& memberList, const std::string& memberName);
    static ServiceResult SavePayment(GymList<PaymentRecord>& payList, bool isEdit, int index,
                                     const std::string& id, const std::string& memberName,
                                     const std::string& amountStr, const std::string& dateStr,
                                     const std::string& status);
    static void DeletePayment(GymList<PaymentRecord>& payList, int index);
};

#endif