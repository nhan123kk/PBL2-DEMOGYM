#include "MemberService.h"

int MemberService::GetPlanMonths(const std::string& plan) {
    if (plan == "Basic 3 Thang") return 3;
    if (plan == "VIP 6 Thang") return 6;
    if (plan == "VIP 12 Thang") return 12;
    return 1;
}

std::string MemberService::GenerateNextId(const GymList<Member>& memberList) {
    return GenerateNextMemberIdAlgo(memberList);
}

GymList<int> MemberService::SearchAndFilter(const GymList<Member>& memberList, const std::string& keyword,
                                            bool active, bool almost, bool expired) {
    return SearchAndFilterMembersAlgo(memberList, keyword, active, almost, expired);
}

ServiceResult MemberService::AddMember(GymList<Member>& memberList, GymList<PaymentRecord>& payList,
                                       const std::string& id, const std::string& name,
                                       const std::string& phone, const std::string& plan) {
    if (name.empty() || phone.empty())
        return { false, "Vui lòng nhập đầy đủ Họ Tên và SĐT!" };
    if (!Person::isValidPhone(phone))
        return { false, "SĐT phải gồm 10 số (đầu 03, 05, 07, 08, 09)!" };
    if (IsDuplicatePhoneAlgo(memberList, phone, -1))
        return { false, "Số điện thoại này đã được đăng ký!" };

    std::string sDate = GetTodayDateString();
    std::string eDate = AddMonthsToDate(sDate, GetPlanMonths(plan));

    memberList.push_back(Member(id, name, phone, plan, true, sDate, eDate));
    payList.push_back(PaymentRecord(GenerateNextPaymentIdAlgo(payList), name,
                                    GetPlanPriceAlgo(plan), sDate, "Chua thanh toan"));

    memberList.saveToFile("data/members.txt");
    payList.saveToFile("data/payments.txt");
    return { true, "Thêm hội viên thành công!" };
}

ServiceResult MemberService::EditMember(GymList<Member>& memberList, GymList<PaymentRecord>& payList,
                                        int index, const std::string& id, const std::string& name,
                                        const std::string& phone, const std::string& plan) {
    if (index < 0 || index >= memberList.size()) return { false, "Hội viên không tồn tại!" };
    if (name.empty() || phone.empty())
        return { false, "Vui lòng nhập đầy đủ Họ Tên và SĐT!" };
    if (!Person::isValidPhone(phone))
        return { false, "SĐT phải gồm 10 số (đầu 03, 05, 07, 08, 09)!" };
    if (IsDuplicatePhoneAlgo(memberList, phone, index))
        return { false, "Số điện thoại này đã được đăng ký!" };

    std::string sDate = memberList[index].getStartDate();
    std::string eDate = AddMonthsToDate(sDate, GetPlanMonths(plan));
    std::string oldName = memberList[index].getName();

    memberList.erase(index);
    memberList.insert(index, Member(id, name, phone, plan, true, sDate, eDate));
    CascadeUpdateInvoicesAlgo(payList, oldName, name, plan);

    memberList.saveToFile("data/members.txt");
    payList.saveToFile("data/payments.txt");
    return { true, "Cập nhật hội viên thành công!" };
}

void MemberService::DeleteMember(GymList<Member>& memberList, GymList<PaymentRecord>& payList, int index) {
    if (index < 0 || index >= memberList.size()) return;
    CascadeDeleteUnpaidInvoicesAlgo(payList, memberList[index].getName(), false);
    memberList.erase(index);

    memberList.saveToFile("data/members.txt");
    payList.saveToFile("data/payments.txt");
}

void MemberService::RestoreMember(GymList<Member>& memberList, int index, const Member& member) {
    if (index >= 0 && index <= memberList.size()) memberList.insert(index, member);
    else memberList.push_back(member);
    memberList.saveToFile("data/members.txt");
}

void MemberService::RenewPlan(GymList<Member>& memberList, GymList<PaymentRecord>& payList,
                              int index, const std::string& newPlan) {
    if (index < 0 || index >= memberList.size()) return;
    Member m = memberList[index];
    std::string baseStart = (m.getRemainingDays() <= 0) ? GetTodayDateString() : m.getEndDate();
    std::string newEndDate = AddMonthsToDate(baseStart, GetPlanMonths(newPlan));

    memberList.erase(index);
    memberList.insert(index, Member(m.getId(), m.getName(), m.getPhone(), newPlan, true, baseStart, newEndDate));
    payList.push_back(PaymentRecord(GenerateNextPaymentIdAlgo(payList), m.getName(),
                                    GetPlanPriceAlgo(newPlan), GetTodayDateString(), "Chua thanh toan"));

    memberList.saveToFile("data/members.txt");
    payList.saveToFile("data/payments.txt");
}

void MemberService::CancelPlan(GymList<Member>& memberList, GymList<PaymentRecord>& payList, int index) {
    if (index < 0 || index >= memberList.size()) return;
    Member m = memberList[index];
    std::string today = GetTodayDateString();

    memberList.erase(index);
    memberList.insert(index, Member(m.getId(), m.getName(), m.getPhone(), "Không có gói", false, today, today));
    CascadeDeleteUnpaidInvoicesAlgo(payList, m.getName(), true);

    memberList.saveToFile("data/members.txt");
    payList.saveToFile("data/payments.txt");
}