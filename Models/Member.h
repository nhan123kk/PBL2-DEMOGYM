#pragma once
#include <string>
#include "Person.h"
using namespace std;

class Member : public Person {
  private:
    string plan;
    bool isActive;
    string startDate, endDate;

  public:
    Member(string i = "", string n = "", string p = "", string pl = "", bool act = true,
           string sDate = "", string eDate = "")
        : Person(i, n, p), plan(pl), isActive(act), startDate(sDate), endDate(eDate) {
        joined = startDate;
    }

  private:
    bool waiting = false;
    string joined;
    string planBill = "-";

  public:
    bool pending() const { return waiting; }
    void setPending(bool value) { waiting = value; }
    void linkBill(const string &id) { planBill = id; }
    string billId() const { return planBill; }
    string getJoined() const { return joined; }
    void setJoined(const string &value) { joined = value; }
    void editContact(const string &n, const string &p) {
        name = n;
        phone = p;
    }
    string getType() const { return plan; }
    string getPlan() const { return plan; }
    string getStartDate() const { return startDate; }
    string getEndDate() const { return endDate; }
    bool isEnabled() const { return isActive; }

    void setStartDate(const string &d) { startDate = d; }
    void setEndDate(const string &d) { endDate = d; }
    void setIsActive(bool act) { isActive = act; }

    string getRoleDescription() const override { return "Hội viên (" + plan + ")"; }
};
