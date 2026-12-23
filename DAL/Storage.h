#pragma once
#include "../Models/Account.h"
#include <filesystem>
#include <ctime>
#include "../Models/Visit.h"
#include <fstream>
#include <map>
#include <iomanip>
#include <sstream>
#include <vector>
#include <set>

namespace Store {
void lockDatabase();
namespace fs = std::filesystem;
inline std::map<string, int> highest;
inline bool legacy = false;
inline unsigned long long revision = 0;
inline const string marker = "data/.pending";
inline const std::set<string> names = {"members",   "payments", "pt", "schedule",
                                       "equipment", "accounts", "ids", "audit", "visits", "registrations"};
// Trả về false nếu đã gặp mã hoặc số điện thoại này ở dòng trước.
inline bool addUnique(set<string> &values, const string &value) {
    if (values.count(value) > 0)
        return false;
    values.insert(value);
    return true;
}

inline string path(const string &key) {
    if (!names.count(key))
        throw runtime_error("Invalid data key");
    return "data/" + key + ".txt";
}
inline void write(const string &dest, const string &data) {
    ofstream out;
    out.exceptions(ios::failbit | ios::badbit);
    out.open(dest, ios::binary);
    out << data;
    out.close();
}
// Nếu lần lưu trước bị ngắt, phục hồi các file từ bản sao .bak.
inline void recover() {
    if (!fs::exists(marker))
        return;
    ifstream f(marker);
    string key;
    int count = 0;
    while (getline(f, key)) {
        if (!key.empty() && key[0] == '-') {
            fs::remove(path(key.substr(1)));
            ++count;
            continue;
        }
        string p = path(key);
        fs::copy_file(p + ".bak", p, fs::copy_options::overwrite_existing);
        count++;
    }
    if (!count || !f.eof())
        throw runtime_error("Invalid recovery journal");
    f.close();
    fs::remove(marker);
}
// Chỉ DAL biết thứ tự cột và ký tự phân cách trong từng file.
inline string toRow(const Visit &v) {
    return v.memberId + "|" + v.arrival + "|" + v.departure;
}
inline string toRow(const Account &a) {
    return a.getUsername() + "|" + a.getPassword() + "|" + (a.isAdmin() ? "0" : "1");
}
inline string toRow(const Member &m) {
    return m.getId() + "|" + m.getName() + "|" + m.getPhone() + "|" + m.getPlan() + "|" +
           (m.isEnabled() ? "1" : "0") + "|" + m.getStartDate() + "|" + m.getEndDate() +
           "|" + m.getJoined() + "|" + m.billId();
}
inline string toRow(const PersonalTrainer &t) {
    return t.getId() + "|" + t.getName() + "|" + t.getPhone() + "|" + t.getSpecialty() +
           "|" + t.getShift() + "|" + t.getStatus();
}
inline string toRow(const Equipment &e) {
    return e.getId() + "|" + e.getName() + "|" + e.getType() + "|" + e.getQuantity() + "|" + e.getStatus();
}
inline string toRow(const GymClass &c) {
    return c.getTimeSlot() + "|" + c.getClassName() + "|" + c.getTrainerName() + "|" +
           c.getRoom() + "|" + c.getStatus();
}
inline string toRow(const PaymentRecord &p) {
    return p.getId() + "|" + p.getMemberId() + "|" + to_string(p.getAmount()) + "|" +
           p.getDate() + "|" + p.getStatus() + "|" + p.getMemberName() + "|" + p.getPlan() +
           "|" + p.startDate() + "|" + p.endDate() + "|" + p.cancelReason();
}
template <class T> string encode(const GymList<T> &rows) {
    string result;
    for (const T &item : rows)
        result += toRow(item) + "\n";
    return result;
}
inline int number(const string &id, const string &prefix) {
    if (id.substr(0, 2) != prefix || id.size() < 3 || id.size() > 11 ||
        id.find_first_not_of("0123456789", 2) != string::npos)
        return -1;
    return stoi(id.substr(2));
}
inline string next(const string &prefix) {
    int n = highest.at(prefix);
    if (n >= 999999999)
        throw runtime_error("ID limit");
    ostringstream out;
    out << prefix << setfill('0') << setw(prefix == "GD" ? 4 : 3) << n + 1;
    return out.str();
}
// Ghi file tạm trước. Chỉ thay file chính khi đã sao lưu xong.
inline string actor = "SYSTEM";
inline string readAll(const string &key) {
    ifstream input(path(key));
    if (!input) throw runtime_error("Khong doc duoc " + path(key));
    string line, result;
    while (getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        result += line + "\n";
    }
    if (input.bad()) throw runtime_error("Loi doc " + key);
    return result;
}
inline string timestamp() {
    time_t now = time(nullptr);
    char buffer[32];
    strftime(buffer, sizeof(buffer), "%d/%m/%Y %H:%M:%S", localtime(&now));
    return buffer;
}
// Nhật ký cùng giao dịch với dữ liệu. Không ghi mật khẩu hoặc nội dung bảng.
inline void commit(map<string, string> changes, vector<string> issued = {}, string action = "") {
    if (action.empty()) {
        for (const auto &entry : changes) action += entry.first + " ";
        for (const string &id : issued) action += id + " ";
    }
    string history = fs::exists(path("audit")) ? readAll("audit") : "";
    changes["audit"] = history + timestamp() + "|" + actor + "|" + action + "\n";

    map<string, int> counters = highest;
    for (const string &id : issued) {
        string prefix = id.substr(0, 2);
        if (id != next(prefix))
            throw runtime_error("ID conflict");
        ++counters.at(prefix);
    }
    if (!issued.empty())
        for (auto &kv : counters)
            changes["ids"] += kv.first + "|" + to_string(kv.second) + "\n";
    if (fs::exists(marker))
        throw runtime_error("Recovery required");
    string journal;
    for (auto &kv : changes) {
        string p = path(kv.first);
        write(p + ".tmp", kv.second);
        if (!fs::exists(p) && (kv.first == "ids" || kv.first == "visits" || kv.first == "registrations" || kv.first == "audit")) {
            journal += "-" + kv.first + "\n";
            continue;
        }
        fs::copy_file(p, p + ".bak", fs::copy_options::overwrite_existing);
        journal += kv.first + "\n";
    }
    write(marker + ".tmp", journal);
    fs::rename(marker + ".tmp", marker);
    try {
        for (auto &kv : changes) {
            string p = path(kv.first);
            fs::remove(p);
            fs::rename(p + ".tmp", p);
        }
        fs::remove(marker);
    } catch (...) {
        recover();
        throw;
    }
    highest.swap(counters);
    ++revision;
}
template <class T>
void install(const string &key, GymList<T> &dest, GymList<T> &fresh, vector<string> issued = {}) {
    string action = key + " ";
    if (fresh.size() < dest.size()) action += "DELETE";
    else if (fresh.size() > dest.size()) action += "ADD";
    else action += "UPDATE";
    for (const string &id : issued) action += " " + id;
    commit({{key, encode(fresh)}}, issued, action);
    dest.swap(fresh);
}
template <class T> bool validIndex(const GymList<T> &rows, int i) { return i >= 0 && i < rows.size(); }
template <class T> int findId(const GymList<T> &rows, const string &id) {
    for (int i = 0; i < rows.size(); ++i)
        if (rows[i].getId() == id)
            return i;
    return -1;
}
} // namespace Store

#include "../algorithm/Validation.h"

namespace Store {
using Fields = vector<string>;
// Mỗi lần gọi next đọc một dòng và tách các cột theo dấu |.
class TextReader {
    string fileName;
    ifstream file;
    int lineNumber = 0;

  public:
    TextReader(const string &key) : fileName(path(key)), file(fileName) {
        if (!file)
            throw runtime_error("Khong mo duoc " + fileName);
    }

    void invalidRow() const {
        throw runtime_error(fileName + " - dong sai: " + to_string(lineNumber));
    }

    bool next(Fields &fields, int columnCount) {
        string line;
        if (!getline(file, line)) {
            if (file.bad() || !file.eof())
                throw runtime_error("Loi doc " + fileName);
            return false;
        }
        lineNumber++;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
            line.erase(0, 3);

        fields.clear();
        stringstream row(line);
        string value;
        while (getline(row, value, '|'))
            fields.push_back(value);
        if (line.empty() || line.back() == '|' || (int)fields.size() != columnCount)
            invalidRow();
        return true;
    }

    // Tài khoản và bộ đếm mã có quy tắc riêng nên chỉ gọi next.
    bool nextRecord(Fields &fields, int columnCount) {
        if (!next(fields, columnCount))
            return false;
        for (int i = 0; i < columnCount; i++) {
            if (!InputRules::text(fields[i]))
                invalidRow();
        }
        return true;
    }
};

inline void init() {
    recover();
    highest.clear();
    legacy = !fs::exists(path("ids"));
    if (legacy) {
        for (auto pair : map<string, string>{
                 {"members", "HV"}, {"payments", "GD"}, {"equipment", "TB"}, {"pt", "PT"}}) {
            ifstream f(path(pair.first));
            string line;
            int high = 0;
            while (getline(f, line)) {
                if (line.compare(0, 3, "\xEF\xBB\xBF") == 0)
                    line.erase(0, 3);
                int id = number(line.substr(0, line.find('|')), pair.second);
                if (id <= 0)
                    throw runtime_error("Ma sai trong " + path(pair.first));
                high = max(high, id);
            }
            if (!f.eof() || f.bad())
                throw runtime_error("Loi doc " + path(pair.first));
            highest[pair.second] = high;
        }
        return;
    }
    TextReader reader("ids");
    Fields f;
    while (reader.next(f, 2)) {
        if (f[1].empty() || f[1].size() > 9 || f[1].find_first_not_of("0123456789") != string::npos)
            reader.invalidRow();
        if (highest.count(f[0]) != 0)
            reader.invalidRow();
        highest[f[0]] = stoi(f[1]);
    }
    for (string s : {"HV", "GD", "PT", "TB"})
        if (!highest.count(s))
            throw runtime_error("Thieu bo dem " + s);
}
inline bool idValid(const string &id, const string &prefix) {
    int v = number(id, prefix);
    return v > 0 && v <= highest.at(prefix);
}
inline bool validDate(const string &s) {
    int a, b, c;
    return InputRules::date(s, a, b, c);
}
} // namespace Store

