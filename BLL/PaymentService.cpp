#include "../algorithm/LinearSearch.h"
#include "AccountManager.h"
#include "../DAL/FileLoader.h"
#include "../algorithm/Validation.h"
#include "PaymentService.h"

std::string PaymentService::GenerateNextId(const GymList<PaymentRecord> &payList) {
    return Store::next("GD");
}

GymList<int> PaymentService::SearchPayments(const GymList<PaymentRecord> &payList,
                                            const std::string &keyword) {
    return SearchPaymentsAlgo(payList, keyword);
}

RevenueStats PaymentService::GetRevenueStats(const GymList<PaymentRecord> &payList) {
    RequireAccess(true);
    RevenueStats stats;
    time_t t = time(0);
    tm *now = localtime(&t);
    int curDay = now->tm_mday, curMonth = now->tm_mon + 1, curYear = now->tm_year + 1900;

    for (int i = 0; i < payList.size(); i++) {
        if (payList[i].paid()) {
            long long amt = payList[i].getAmount();
            stats.revTotal += amt;

            int d = 0, m = 0, y = 0;
            if (sscanf(payList[i].getDate().c_str(), "%d/%d/%d", &d, &m, &y) == 3 && y == curYear) {
                stats.revYear += amt;
                if (m == curMonth) {
                    stats.revMonth += amt;
                    if (d == curDay)
                        stats.revToday += amt;
                }
            }
        }
    }
    return stats;
}


// Mỗi hóa đơn gói tập đã thu có một khoảng hiệu lực [ngày đầu, ngày hết hạn).
// Chọn gói đang dùng theo ngày, không ghi đè gói hiện tại khi gia hạn sớm.
void PaymentService::Prepare(GymList<Member> &members, GymList<PaymentRecord> &payments, bool migrate) {
    map<string, vector<int>> byMember;
    map<string, int> byId;
    for (int i = 0; i < payments.size(); ++i) {
        byMember[payments[i].getMemberId()].push_back(i);
        byId[payments[i].getId()] = i;
    }
    int today = DateKey(GetTodayDateString());
    for (Member &m : members) {
        const vector<int> &list = byMember[m.getId()];
        string id = m.billId();
        if (id != "-" && (!byId.count(id) || payments[byId[id]].getMemberId() != m.getId()))
            throw runtime_error("Sai lien ket hoa don " + m.getId());
        if (migrate) {
            // Dữ liệu cũ chỉ có tên. Không suy đoán nếu có nhiều giao dịch.
            int index = id != "-" ? byId[id] : (list.size() == 1 ? list[0] : -1);
            if (index >= 0) {
                PaymentRecord &p = payments[index];
                if (p.pending() && PlanFor(p.getPlan()).price != p.getAmount() &&
                    p.getPlan()!="Chưa rõ (dữ liệu cũ)") throw runtime_error("Sai don gia " + p.getId());
                if (PlanFor(m.getPlan()).price == p.getAmount() &&
                    (p.getPlan() == m.getPlan() || p.getPlan() == "Chưa rõ (dữ liệu cũ)")) {
                    p = PaymentRecord(p.getId(),m.getId(),p.getAmount(),p.getDate(),p.getStatus(),
                                      p.getMemberName(),m.getPlan());
                    if (p.paid() && m.isEnabled() && DateKey(m.getStartDate()) < DateKey(m.getEndDate()))
                        p.setPeriod(m.getStartDate(), m.getEndDate());
                }
            }
        }
        int active = -1, pending = -1, latest = -1;
        int lastEnd = 0;
        for (int i : list) {
            const PaymentRecord &p = payments[i];
            if (p.pending()) {
                if (p.getPlan()!="Chưa rõ (dữ liệu cũ)" && PlanFor(p.getPlan()).price != p.getAmount())
                    throw runtime_error("Sai don gia " + p.getId());
                pending = i;
                continue;
            }
            if (!p.paid() || p.startDate() == "-") continue;
            int start = DateKey(p.startDate()), end = DateKey(p.endDate());
            if (start < lastEnd) throw runtime_error("Trung ky tap " + m.getId());
            lastEnd = end;
            if (start <= today) latest = i;
            if (start <= today && today < end) active = i;
        }
        int chosen = active >= 0 ? active : (pending >= 0 ? pending : latest);
        string joined = m.getJoined();
        if (chosen >= 0) {
            const PaymentRecord &p = payments[chosen];
            string first = p.pending() ? p.getDate() : p.startDate();
            string end = p.pending() ? first : p.endDate();
            m = Member(m.getId(),m.getName(),m.getPhone(),p.getPlan(),active >= 0,first,end);
            m.setJoined(joined);
            m.linkBill(p.getId());
            m.setPending(p.pending());
        } else {
            m.setIsActive(false);
            m.setPending(false);
            m.linkBill("-");
        }
    }
}

ServiceResult PaymentService::Confirm(GymList<Member> &members, GymList<PaymentRecord> &payments, int i) {
    RequireAccess();
    if (!Store::validIndex(payments,i) || !payments[i].pending())
        return {false,"Chỉ thu hóa đơn đang chờ."};
    const PaymentRecord &p = payments[i];
    int member = Store::findId(members,p.getMemberId());
    if (member < 0) return {false,"Không tìm thấy hội viên."};
    MembershipPlan plan = PlanFor(p.getPlan());
    if (plan.months == 0 || plan.price != p.getAmount())
        return {false,"Sai giá hoặc gói cũ. Admin cần đối chiếu."};
    string today = GetTodayDateString(), first = today;
    for (int j = 0; j < payments.size(); j++) {
        const PaymentRecord &other = payments[j];
        if (other.getMemberId() != p.getMemberId()) continue;
        if (j < i && other.pending()) return {false,"Hãy xử lý hóa đơn cũ trước."};
        if (other.paid() && DateKey(other.endDate()) > DateKey(first)) first = other.endDate();
    }
    string end = AddMonthsToDate(first, plan.months);
    if (end.empty()) return {false,"Ngày vượt giới hạn."};
    GymList<Member> nextMembers = members;
    GymList<PaymentRecord> next = payments;
    next[i] = PaymentRecord(p.getId(),p.getMemberId(),plan.price,today,"Da thanh toan",
                            members[member].getName(),p.getPlan());
    next[i].setPeriod(first,end);
    Prepare(nextMembers,next,false);
    SaveMembersAndPayments(nextMembers,next,{},"PAID " + p.getId() + " " + p.getMemberId());
    members.swap(nextMembers);
    payments.swap(next);
    return {true,"Đã thu. Hiệu lực " + first + " - " + end};
}

ServiceResult PaymentService::Cancel(GymList<Member> &members, GymList<PaymentRecord> &payments,
                                     int i, const string &reason) {
    RequireAccess(true);
    if (!Store::validIndex(payments,i) || payments[i].cancelled())
        return {false,"Giao dịch không hợp lệ."};
    if (!InputRules::text(reason) || reason.size() < 3 || reason.size() > 48)
        return {false,"Nhập lý do hủy từ 3 đến 48 byte."};
    const PaymentRecord &p = payments[i];
    if (p.paid() && p.startDate() != "-") {
        for (int j=i+1; j<payments.size(); ++j)
            if (payments[j].getMemberId()==p.getMemberId() && payments[j].paid() &&
                payments[j].startDate()!="-") return {false,"Hủy kỳ sau trước."};
    }
    GymList<Member> nextMembers = members;
    GymList<PaymentRecord> next = payments;
    next[i].cancel(reason);
    int index = Store::findId(nextMembers,p.getMemberId());
    if (index >= 0 && nextMembers[index].billId() == p.getId()) {
        Member &m = nextMembers[index];
        string joined = m.getJoined();
        m = Member(m.getId(),m.getName(),m.getPhone(),"Không có gói",false,joined,joined);
        m.setJoined(joined);
    }
    Prepare(nextMembers,next,false);
    SaveMembersAndPayments(nextMembers,next,{},"CANCEL " + p.getId() + " " + reason);
    members.swap(nextMembers);
    payments.swap(next);
    return {true,"Đã hủy và giữ lịch sử."};
}
