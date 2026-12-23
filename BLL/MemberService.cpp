#include "../algorithm/LinearSearch.h"
#include "MemberService.h"
#include "AccountManager.h"
#include "../DAL/FileLoader.h"
#include "../algorithm/Validation.h"
namespace {
struct Removed {
    Member member;
    int index;
};
vector<Removed> undo;
// Lưu cả hai danh sách thành công rồi mới cập nhật dữ liệu trên màn hình.
ServiceResult save(GymList<Member> &members, GymList<PaymentRecord> &payments, GymList<Member> &newMembers,
                   GymList<PaymentRecord> &newPayments, vector<string> ids, const string &action) {
    SaveMembersAndPayments(newMembers, newPayments, ids, action);
    members.swap(newMembers);
    payments.swap(newPayments);
    return {true, "Đã lưu."};
}
bool goodContact(const GymList<Member> &m, int i, const string &name, const string &phone) {
    return InputRules::text(name) && ValidateVietnamPhone(phone) && !IsDuplicatePhoneAlgo(m, phone, i);
}
PaymentRecord bill(const Member &m) {
    return PaymentRecord(Store::next("GD"), m.getId(), PlanFor(m.getPlan()).price, GetTodayDateString(),
                         "Chua thanh toan", m.getName(), m.getPlan());
}
} // namespace
int MemberService::GetPlanMonths(const string &plan) { return PlanFor(plan).months; }
string MemberService::GenerateNextId(const GymList<Member> &) { return Store::next("HV"); }
void MemberService::ClearUndo() { undo.clear(); }

int MemberService::RemainingDays(const Member &member) {
    return CalculateRemainingDays(member.getEndDate());
}

MemberStatus MemberService::GetStatus(const Member &member) {
    if (member.pending()) return MemberStatus::Pending;
    int days = RemainingDays(member);
    if (!member.isEnabled() || days <= 0)
        return MemberStatus::Expired;
    if (days <= 15)
        return MemberStatus::AlmostExpired;
    return MemberStatus::Active;
}

GymList<int> MemberService::SearchAndFilter(const GymList<Member> &memberList,
                                               const string &searchStr, bool filterActive,
                                               bool filterAlmost, bool filterExpired, bool pending) {
    GymList<int> filteredIndices;
    for (int i = 0; i < memberList.size(); i++) {
        bool matchSearch = ContainsSubstringAlgo(memberList[i].getName(), searchStr) ||
                           ContainsSubstringAlgo(memberList[i].getId(), searchStr) ||
                           ContainsSubstringAlgo(memberList[i].getPhone(), searchStr);
        if (!matchSearch)
            continue;

        MemberStatus status = GetStatus(memberList[i]);
        if ((status == MemberStatus::Pending && pending) ||
            (status == MemberStatus::Active && filterActive) ||
            (status == MemberStatus::AlmostExpired && filterAlmost) ||
            (status == MemberStatus::Expired && filterExpired))
            filteredIndices.push_back(i);
    }
    return filteredIndices;
}

ServiceResult MemberService::AddMember(GymList<Member> &members, GymList<PaymentRecord> &payments,
                                       const string &id, const string &name, const string &phone,
                                       const string &plan) {
    RequireAccess();
    if (!goodContact(members, -1, name, phone))
        return {false, "Tên hoặc SĐT không hợp lệ hay đã trùng SĐT."};
    if (!GetPlanMonths(plan) || id != GenerateNextId(members))
        return {false, "Kiểm tra mã và gói."};
    GymList<Member> newMembers = members;
    GymList<PaymentRecord> newPayments = payments;
    string start = GetTodayDateString();
    Member person(id, name, phone, plan, false, start, start);
    person.setPending(true);
    PaymentRecord invoice = bill(person);
    person.linkBill(invoice.getId());
    newMembers.push_back(person);
    newPayments.push_back(invoice);
    return save(members, payments, newMembers, newPayments, {id, invoice.getId()}, "REGISTER");
}
ServiceResult MemberService::EditMember(GymList<Member> &members, GymList<PaymentRecord> &, int i,
                                        const string &id, const string &name, const string &phone,
                                        const string &) {
    RequireAccess();
    if (!Store::validIndex(members, i) || members[i].getId() != id ||
        !goodContact(members, i, name, phone))
        return {false, "Kiểm tra mã, tên và SĐT."};
    GymList<Member> newMembers = members;
    newMembers[i].editContact(name, phone);
    Store::commit({{"members",Store::encode(newMembers)}}, {}, "CONTACT " + id);
    members.swap(newMembers);
    return {true, "Đã cập nhật."};
}
ServiceResult MemberService::DeleteMember(GymList<Member> &members, GymList<PaymentRecord> &payments,
                                          int i) {
    RequireAccess(true);
    if (!Store::validIndex(members,i)) return {false,"Không tìm thấy hội viên."};
    const Member &m = members[i];
    for (const PaymentRecord &p : payments)
        if (p.getMemberId() == m.getId() && (p.pending() ||
            (p.paid() && CalculateRemainingDays(p.endDate()) > 0)))
            return {false,"Còn hóa đơn chờ hoặc kỳ tập. Hãy xử lý trước."};
    GymList<Member> next = members;
    next.erase(i);
    Store::commit({{"members",Store::encode(next)}}, {}, "ARCHIVE " + m.getId());
    undo.push_back({m,i});
    members.swap(next);
    return {true,"Đã lưu trữ hội viên."};
}

ServiceResult MemberService::RestoreMember(GymList<Member> &members, GymList<PaymentRecord> &) {
    RequireAccess(true);
    if (undo.empty()) return {false,"Không có thao tác để hoàn tác."};
    const Removed &item = undo.back();
    if (Store::findId(members,item.member.getId()) >= 0 ||
        IsDuplicatePhoneAlgo(members,item.member.getPhone(),-1))
        return {false,"Trùng mã hoặc SĐT."};
    GymList<Member> next = members;
    next.insert(min(item.index,next.size()),item.member);
    Store::commit({{"members",Store::encode(next)}}, {}, "RESTORE " + item.member.getId());
    members.swap(next);
    undo.pop_back();
    return {true,"Đã khôi phục."};
}

ServiceResult MemberService::RenewPlan(GymList<Member> &members, GymList<PaymentRecord> &payments,
                                       int i, const string &plan) {
    RequireAccess();
    if (!Store::validIndex(members,i) || !GetPlanMonths(plan)) return {false,"Gói không hợp lệ."};
    const Member &old = members[i];
    for (const PaymentRecord &p : payments)
        if (p.getMemberId()==old.getId() && p.pending())
            return {false,"Đã có hóa đơn chờ. Mở Payment để xử lý."};
    GymList<Member> next = members;
    GymList<PaymentRecord> bills = payments;
    string today = GetTodayDateString();
    Member request(old.getId(),old.getName(),old.getPhone(),plan,false,today,today);
    PaymentRecord invoice = bill(request);
    bills.push_back(invoice);
    if (GetStatus(old)==MemberStatus::Expired) {
        request.setJoined(old.getJoined());
        request.setPending(true);
        request.linkBill(invoice.getId());
        next[i] = request;
    }
    return save(members,payments,next,bills,{invoice.getId()},"RENEW " + old.getId());
}
