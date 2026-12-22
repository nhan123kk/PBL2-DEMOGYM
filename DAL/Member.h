#ifndef MEMBER_H
#define MEMBER_H

#include <iostream>
#include <string>

// Nhúng 6 file thuật toán độc lập từ thư mục algorithm/
#include "algorithm/DynamicArray.h"
#include "algorithm/LinearSearch.h"
#include "algorithm/DateCalculation.h"
#include "algorithm/StringParsing.h"
#include "algorithm/Validation.h"
#include "algorithm/AutoIdAndCascade.h"

using namespace std;

// 1. TÍNH TRỪU TƯỢNG (ABSTRACT BASE CLASSES)
class GymEntity {
public:
    virtual ~GymEntity() {}
    virtual string toFileString() const = 0;
};

class Person : public GymEntity {
protected:
    string id, name, phone;

public:
    Person(string i = "", string n = "", string p = "") : id(i), name(n), phone(p) {}
    virtual ~Person() {}

    string getId() const { return id; }
    string getName() const { return name; }
    string getPhone() const { return phone; }

    static bool isValidPhone(const string& p) { return ValidateVietnamPhone(p); }

    bool setPhone(const string& newPhone) {
        if (isValidPhone(newPhone)) { phone = newPhone; return true; }
        return false;
    }

    virtual string getRoleDescription() const = 0;
};

// 2. TÍNH KẾ THỪA (INHERITANCE) & ĐA HÌNH ĐỘNG (OVERRIDE)
class Member : public Person {
private:
    string plan; 
    bool isActive;
    string startDate, endDate;

public:
    Member(string i="", string n="", string p="", string pl="", bool act=true, string sDate="", string eDate="") 
        : Person(i, n, p), plan(pl), isActive(act), startDate(sDate), endDate(eDate) {
        if (startDate.empty()) startDate = GetTodayDateString();
        int months = (plan == "Basic 3 Thang") ? 3 : ((plan == "VIP 6 Thang") ? 6 : ((plan == "VIP 12 Thang") ? 12 : 1));
        if (endDate.empty() || (months == 12 && endDate.find("2026") != string::npos && startDate.find("2026") != string::npos && endDate.substr(3,2) == startDate.substr(3,2))) {
            endDate = AddMonthsToDate(startDate, months);
        }
    }

    string getType() const { return plan; } 
    string getPlan() const { return plan; }
    string getStartDate() const { return startDate; }
    string getEndDate() const { return endDate; }
    int getRemainingDays() const { return CalculateRemainingDays(endDate); }
    bool getIsActive() const { return getRemainingDays() > 0 && isActive; }

    void setStartDate(const string& d) { startDate = d; }
    void setEndDate(const string& d) { endDate = d; }
    void setIsActive(bool act) { isActive = act; }

    string getRoleDescription() const override { return "Hội viên (" + plan + ")"; }
    string toFileString() const override {
        return id + "|" + name + "|" + phone + "|" + plan + "|" + (getIsActive() ? "1" : "0") + "|" + startDate + "|" + endDate;
    }
};

class PersonalTrainer : public Person {
private:
    string specialty, shift, status;
public:
    PersonalTrainer(string i="", string n="", string p="", string spec="", string sh="", string st="Hoạt động") 
        : Person(i, n, p), specialty(spec), shift(sh), status(st) {}

    string getSpecialty() const { return specialty; }
    string getShift() const { return shift; }
    string getStatus() const { return status; }

    string getRoleDescription() const override { return "HLV: " + specialty; }
    string toFileString() const override {
        return id + "|" + name + "|" + phone + "|" + specialty + "|" + shift + "|" + status;
    }
};

class Equipment : public GymEntity {
private:
    string id, name, type, quantity, status;
public:
    Equipment(string i="", string n="", string t="", string q="", string s="") 
        : id(i), name(n), type(t), quantity(q), status(s) {}
    string getId() const { return id; }
    string getName() const { return name; }
    string getType() const { return type; }
    string getQuantity() const { return quantity; }
    string getStatus() const { return status; }

    string toFileString() const override {
        return id + "|" + name + "|" + type + "|" + quantity + "|" + status;
    }
};

class GymClass : public GymEntity {
private:
    string time, className, trainer, room, status;
public:
    GymClass(string t="", string n="", string tr="", string r="", string s="") 
        : time(t), className(n), trainer(tr), room(r), status(s) {}
    string getTimeSlot() const { return time; }
    string getClassName() const { return className; }
    string getTrainerName() const { return trainer; }
    string getRoom() const { return room; }
    string getStatus() const { return status; }

    string toFileString() const override {
        return time + "|" + className + "|" + trainer + "|" + room + "|" + status;
    }
};

class PaymentRecord : public GymEntity {
private:
    string paymentId, memberRef; double amount; string date, status;
public:
    PaymentRecord(string pid="", string mRef="", double amt=0.0, string d="", string s="") 
        : paymentId(pid), memberRef(mRef), amount(amt), date(d), status(s) {}
    string getPaymentId() const { return paymentId; }
    string getMemberId() const { return memberRef; }
    double getAmount() const { return amount; } 
    string getDate() const { return date; }
    string getStatus() const { return status; }

    string toFileString() const override {
        return paymentId + "|" + memberRef + "|" + to_string((long long)amount) + "|" + date + "|" + status;
    }
};

#endif