#ifndef PAYMENT_SERVICE_H
#define PAYMENT_SERVICE_H

#include "../Models/GymModels.h"
#include "ServiceResult.h"
#include <string>

struct RevenueStats {
    long long revToday = 0, revMonth = 0, revYear = 0, revTotal = 0;
};

class PaymentService {
  public:
    static std::string GenerateNextId(const GymList<PaymentRecord> &payList);
    static GymList<int> SearchPayments(const GymList<PaymentRecord> &payList,
                                       const std::string &keyword);
    static RevenueStats GetRevenueStats(const GymList<PaymentRecord> &payList);
    static void Prepare(GymList<Member> &members, GymList<PaymentRecord> &payments, bool migrate);
    static ServiceResult Confirm(GymList<Member> &members, GymList<PaymentRecord> &payments, int index);
    static ServiceResult Cancel(GymList<Member> &members, GymList<PaymentRecord> &payments,
                                int index, const string &reason);
};

#endif
