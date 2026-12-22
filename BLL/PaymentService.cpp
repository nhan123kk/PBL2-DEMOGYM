#include "PaymentService.h"

std::string PaymentService::GenerateNextId(const GymList<PaymentRecord>& payList) {
    return GenerateNextPaymentIdAlgo(payList);
}

GymList<int> PaymentService::SearchPayments(const GymList<PaymentRecord>& payList, const std::string& keyword) {
    return SearchPaymentsAlgo(payList, keyword);
}

RevenueStats PaymentService::GetRevenueStats(const GymList<PaymentRecord>& payList) {
    return CalculateRevenueStatsAlgo(payList);
}

std::string PaymentService::GetMemberPlan(const GymList<Member>& memberList, const std::string& memberName) {
    return FindMemberPlanByNameAlgo(memberList, memberName);
}

ServiceResult PaymentService::SavePayment(GymList<PaymentRecord>& payList, bool isEdit, int index,
                                          const std::string& id, const std::string& memberName,
                                          const std::string& amountStr, const std::string& dateStr,
                                          const std::string& status) {
    if (memberName.empty() || amountStr.empty())
        return { false, "Vui long nhap ten Hoi vien va So tien!" };

    double amt = 0.0;
    try { amt = std::stod(amountStr); } catch (...) { amt = 0.0; }

    PaymentRecord rec(id, memberName, amt, dateStr, status);
    if (isEdit && index >= 0 && index < payList.size()) {
        payList.erase(index);
        payList.insert(index, rec);
    } else {
        payList.push_back(rec);
    }
    payList.saveToFile("data/payments.txt");
    return { true, "Lưu hóa đơn thành công!" };
}

void PaymentService::DeletePayment(GymList<PaymentRecord>& payList, int index) {
    if (index < 0 || index >= payList.size()) return;
    payList.erase(index);
    payList.saveToFile("data/payments.txt");
}