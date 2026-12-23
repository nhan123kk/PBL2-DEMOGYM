#pragma once
#include "Storage.h"
#include "../algorithm/StringParsing.h"
#include "../Models/MembershipPlan.h"

inline bool hasLedger() { return Store::fs::exists(Store::path("registrations")); }
inline int DateKey(const string &s) {
    int d, m, y;
    if (!InputRules::date(s, d, m, y))
        return -1;
    return DayNumber(d, m, y);
}
// Đọc vào danh sách tạm để một dòng sai không làm mất danh sách đang dùng.
inline void LoadMembers(GymList<Member> &list) {
    using namespace Store;
    set<string> ids, phones;
    TextReader reader("members");
    GymList<Member> temp;
    Fields f;
    while (reader.nextRecord(f, legacy ? 7 : 9)) {
        if (legacy) {
            string start = f[5];
            f.push_back(start);
            f.push_back("-");
        }
        string id = f[0], name = f[1], phone = f[2], plan = f[3];
        string start = f[5], end = f[6], joined = f[7];
        if (!idValid(id, "HV") || !ValidateVietnamPhone(phone))
            reader.invalidRow();
        if (!validDate(start) || !validDate(end) || !validDate(joined))
            reader.invalidRow();
        if (DateKey(start) > DateKey(end))
            reader.invalidRow();
        if (f[4] != "0" && f[4] != "1")
            reader.invalidRow();
        bool active = (f[4] == "1");
        bool noPlan = (plan == "Không có gói" && !active);
        if (PlanFor(plan).months == 0 && !noPlan)
            reader.invalidRow();
        if (!Store::addUnique(ids, id) || !Store::addUnique(phones, phone))
            reader.invalidRow();
        Member m(id, name, phone, plan, active, start, end);
        if (f[8] != "-" && !idValid(f[8], "GD"))
            reader.invalidRow();
        m.linkBill(f[8]);
        m.setJoined(joined);
        temp.push_back(m);
    }
    list.swap(temp);
}
inline void LoadPT(GymList<PersonalTrainer> &list) {
    using namespace Store;
    set<string> ids, phones;
    TextReader reader("pt");
    GymList<PersonalTrainer> temp;
    Fields f;
    while (reader.nextRecord(f, 6)) {
        if (!idValid(f[0], "PT") || !ValidateVietnamPhone(f[2]) || !Store::addUnique(ids, f[0]) ||
            !Store::addUnique(phones, f[2]))
            reader.invalidRow();
        temp.push_back(PersonalTrainer(f[0], f[1], f[2], f[3], f[4], f[5]));
    }
    list.swap(temp);
}
inline void LoadEquipment(GymList<Equipment> &list) {
    using namespace Store;
    set<string> ids;
    TextReader reader("equipment");
    GymList<Equipment> temp;
    Fields f;
    while (reader.nextRecord(f, 5)) {
        if (!idValid(f[0], "TB") || !InputRules::quantity(f[3]) || !Store::addUnique(ids, f[0]))
            reader.invalidRow();
        temp.push_back(Equipment(f[0], f[1], f[2], f[3], f[4]));
    }
    list.swap(temp);
}
inline void LoadSchedule(GymList<GymClass> &list) {
    using namespace Store;
    TextReader reader("schedule");
    GymList<GymClass> temp;
    Fields f;
    while (reader.nextRecord(f, 5)) {
        if (f[0].find('#') != string::npos && !validDate(ExtractDatePartAlgo(f[0])))
            reader.invalidRow();
        if (!InputRules::slot(ExtractTimePartAlgo(f[0])) || !InputRules::room(f[3]) ||
            !InputRules::status(f[4]))
            reader.invalidRow();
        // Gán ngày nhập một lần cho lịch cũ chưa có ngày.
        string slot = f[0].find('#') == string::npos ? GetTodayDateString() + "#" + f[0] : f[0];
        temp.push_back(GymClass(slot, f[1], f[2], f[3], f[4]));
    }
    list.swap(temp);
}
inline void LoadPayments(GymList<PaymentRecord> &list, const GymList<Member> *members = nullptr) {
    using namespace Store;
    set<string> ids;
    // Hóa đơn phiên bản cũ chỉ có tên. Nếu trùng tên thì không tự đoán mã.
    map<string, vector<string>> byName;
    if (legacy && members)
        for (const Member &m : *members)
            byName[m.getName()].push_back(m.getId());
    TextReader reader("payments");
    GymList<PaymentRecord> temp;
    Fields f;
    bool extended = hasLedger();
    while (reader.nextRecord(f, extended ? 10 : (legacy ? 5 : 7))) {
        if (legacy) {
            const vector<string> &matches = byName[f[1]];
            if (matches.size() != 1)
                reader.invalidRow();
            string oldName = f[1];
            f.push_back(oldName);
            f[1] = matches.front();
            f.push_back("Chưa rõ (dữ liệu cũ)");
            if (f[4] == "Đã thanh toán")
                f[4] = "Da thanh toan";
            if (f[4] == "Chưa thanh toán")
                f[4] = "Chua thanh toan";
        }
        long long amt = 0;
        if (!idValid(f[0], "GD") || !idValid(f[1], "HV") || !InputRules::money(f[2], amt) ||
            !validDate(f[3]) || (f[4] != "Da thanh toan" && f[4] != "Chua thanh toan" && f[4] != "Da huy") ||
            !Store::addUnique(ids, f[0]))
            reader.invalidRow();
        PaymentRecord record(f[0], f[1], amt, f[3], f[4], f[5], f[6]);
        if (extended) {
            if (f[7] != "-" || f[8] != "-") {
                if (!validDate(f[7]) || !validDate(f[8]) || DateKey(f[7]) >= DateKey(f[8]) ||
                    record.pending() || PlanFor(f[6]).price != amt) reader.invalidRow();
                record.setPeriod(f[7], f[8]);
            }
            if (record.cancelled()) {
                if (f[9] == "-") reader.invalidRow();
                record.cancel(f[9]);
            } else if (f[9] != "-") reader.invalidRow();
        }
        temp.push_back(record);
    }
    list.swap(temp);
}

inline void ValidateLinks(const GymList<Member> &members, const GymList<PaymentRecord> &bills,
                          const GymList<PersonalTrainer> &trainers, const GymList<GymClass> &classes) {
    set<string> ids;
    for (const Member &m : members)
        ids.insert(m.getId());
    for (const PaymentRecord &b : bills)
        if (b.pending() && !ids.count(b.getMemberId()))
            throw runtime_error("Hoa don thieu hoi vien " + b.getId());
    for (const GymClass &c : classes)
        if (Store::number(c.getTrainerName(), "PT") > 0 &&
            Store::findId(trainers, c.getTrainerName()) < 0)
            throw runtime_error("Lich thieu PT " + c.getTrainerName());
}

inline void LoadAccounts(GymList<Account> &accounts) {
    GymList<Account> tmp;
    set<string> names;
    bool admin = false;
    Store::TextReader reader("accounts");
    Store::Fields f;
    while (reader.next(f, 3)) {
        if (Store::legacy) {
            if (f[1].empty() || f[1].size() > 63 || f[1].find_first_not_of(" ") == string::npos)
                reader.invalidRow();
        }
        if (!InputRules::text(f[0]) || !Store::addUnique(names, f[0]) || (f[2] != "0" && f[2] != "1"))
            reader.invalidRow();
        if (!Store::legacy && (f[1].size() != 104 ||
            f[1].substr(0, 7) != "pbkdf2$" || f[1][39] != '$'))
            reader.invalidRow();
        if (!Store::legacy && (f[1].substr(7, 32).find_first_not_of("0123456789abcdef") != string::npos ||
            f[1].substr(40).find_first_not_of("0123456789abcdef") != string::npos))
            reader.invalidRow();
        if (f[2] == "0")
            admin = true;
        tmp.push_back(Account(f[0], f[1], f[2] == "0" ? ADMIN : STAFF));
    }
    if (!admin)
        throw runtime_error("Thieu quan tri vien");
    accounts.swap(tmp);
}


inline void SaveMembersAndPayments(const GymList<Member> &members,
                                   const GymList<PaymentRecord> &payments,
                                   const vector<string> &ids, string action) {
    map<string, string> changes = {{"members", Store::encode(members)}, {"payments", Store::encode(payments)}};
    for (const string &id : ids) {
        action += " " + id;
        if (id.substr(0,2) == "HV")
            changes["registrations"] = Store::readAll("registrations") + id + "|" +
                                       members[members.size()-1].getJoined() + "\n";
    }
    Store::commit(changes, ids, action);
}

inline void CreateLedger(const GymList<Member> &members, const GymList<PaymentRecord> &payments,
                         const GymList<GymClass> &classes, const GymList<Account> &accounts) {
    string joined;
    for (const Member &m : members) joined += m.getId() + "|" + m.getJoined() + "\n";
    map<string,string> changes = {{"members", Store::encode(members)}, {"payments", Store::encode(payments)},
        {"schedule", Store::encode(classes)}, {"registrations", joined}, {"visits", ""}};
    if (Store::legacy) {
        changes["accounts"] = Store::encode(accounts);
        for (auto &kv : Store::highest)
            changes["ids"] += kv.first + "|" + to_string(kv.second) + "\n";
    }
    Store::commit(changes, {}, "UPGRADE");
    Store::legacy = false;
}

inline bool ValidTimestamp(const string &s) {
    if (s.size()!=19 || !Store::validDate(s.substr(0,10)) ||
        s[10]!=' ' || s[13]!=':' || s[16]!=':') return false;
    for (int i=11; i<19; i++)
        if (i!=13 && i!=16 && (s[i]<'0' || s[i]>'9')) return false;
    return s.substr(11,2)<="23" && s.substr(14,2)<="59" && s.substr(17,2)<="59";
}

inline void LoadVisits(GymList<Visit> &visits,const GymList<Member> &members) {
    Store::TextReader reader("visits");
    Store::Fields f;
    GymList<Visit> temp;
    set<string> inside;
    while (reader.nextRecord(f,3)) {
        if (!Store::idValid(f[0],"HV") || !ValidTimestamp(f[1])) reader.invalidRow();
        if (f[2]!="-") {
            int first=DateKey(f[1].substr(0,10)), last=DateKey(f[2].substr(0,10));
            if (first>last || (first==last && f[1].substr(11)>f[2].substr(11))) reader.invalidRow();
        }
        if (f[2]=="-") {
            if (!Store::addUnique(inside,f[0]) || Store::findId(members,f[0])<0)
                reader.invalidRow();
        } else if (!ValidTimestamp(f[2]) || inside.count(f[0])) reader.invalidRow();
        temp.push_back({f[0],f[1],f[2]});
    }
    visits.swap(temp);
}

inline vector<string> RegistrationDates(const GymList<Member> &members) {
    Store::TextReader reader("registrations");
    Store::Fields f;
    vector<string> result;
    set<string> ids;
    while (reader.nextRecord(f,2)) {
        if (!Store::idValid(f[0],"HV") || !Store::validDate(f[1]) ||
            !Store::addUnique(ids,f[0])) reader.invalidRow();
        result.push_back(f[1]);
    }
    for (const Member &m : members)
        if (!ids.count(m.getId())) throw runtime_error("Thieu lich su dang ky " + m.getId());
    return result;
}

inline vector<string> ReadHistory() {
    ifstream file(Store::path("audit"));
    vector<string> result;
    string line;
    while (getline(file,line)) {
        if (!line.empty() && line.back()=='\r') line.pop_back();
        result.push_back(line);
    }
    if (!file.eof()) throw runtime_error("Loi doc nhat ky");
    return result;
}
