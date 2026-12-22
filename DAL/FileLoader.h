#ifndef FILE_LOADER_H
#define FILE_LOADER_H

#include "Member.h"
#include <fstream>
#include <sstream>
#include <string>
#include <cctype>

inline void LoadMembers(GymList<Member>& list) {
    try {
        ifstream file("data/members.txt"); 
        if (!file.is_open()) return;
        string line;
        while (getline(file, line)) {
            stringstream ss(line);
            string id, name, phone, plan, activeStr, sDate, eDate;
            getline(ss, id, '|'); getline(ss, name, '|'); getline(ss, phone, '|');
            getline(ss, plan, '|'); getline(ss, activeStr, '|');
            getline(ss, sDate, '|'); getline(ss, eDate, '|');
            
            if (!eDate.empty() && eDate.back() == '\r') eDate.pop_back();
            else if (!activeStr.empty() && activeStr.back() == '\r') activeStr.pop_back();
            
            if (!id.empty()) {
                bool isActive = (activeStr == "1" || activeStr == "true" || activeStr.find("Active") != string::npos);
                list.push_back(Member(id, name, phone, plan, isActive, sDate, eDate));
            }
        }
        file.close();
    } catch (...) {}
}

inline void LoadPT(GymList<PersonalTrainer>& list) {
    try {
        ifstream file("data/pt.txt");
        if (!file.is_open()) return;
        string line, id, name, phone, spec, shift, status;
        while (getline(file, line)) {
            stringstream ss(line);
            getline(ss, id, '|'); getline(ss, name, '|'); 
            getline(ss, phone, '|'); getline(ss, spec, '|'); 
            getline(ss, shift, '|'); getline(ss, status, '|');
            
            if (!status.empty() && status.back() == '\r') status.pop_back();
            if (!id.empty()) list.push_back(PersonalTrainer(id, name, phone, spec, shift, status));
        }
        file.close();
    } catch (...) {}
}

inline void LoadSchedule(GymList<GymClass>& list) {
    try {
        ifstream file("data/schedule.txt");
        if (!file.is_open()) return;
        string line, time, name, trainer, room, status;
        while (getline(file, line)) {
            stringstream ss(line);
            getline(ss, time, '|'); getline(ss, name, '|'); 
            getline(ss, trainer, '|'); getline(ss, room, '|'); getline(ss, status, '|');
            if (!status.empty() && status.back() == '\r') status.pop_back();
            if (!time.empty()) list.push_back(GymClass(time, name, trainer, room, status));
        }
        file.close();
    } catch (...) {}
}

inline void LoadEquipment(GymList<Equipment>& list) {
    try {
        ifstream file("data/equipment.txt");
        if (!file.is_open()) return;
        string line, id, name, type, qty, status;
        while (getline(file, line)) {
            stringstream ss(line);
            getline(ss, id, '|'); getline(ss, name, '|'); 
            getline(ss, type, '|'); getline(ss, qty, '|'); getline(ss, status, '|');
            if (!status.empty() && status.back() == '\r') status.pop_back();
            if (!id.empty()) list.push_back(Equipment(id, name, type, qty, status));
        }
        file.close();
    } catch (...) {}
}

inline void LoadPayments(GymList<PaymentRecord>& list) {
    try {
        ifstream file("data/payments.txt");
        if (!file.is_open()) return;
        string line, pid, mid, amtStr, date, status;
        while (getline(file, line)) {
            stringstream ss(line);
            getline(ss, pid, '|'); getline(ss, mid, '|'); 
            getline(ss, amtStr, '|'); getline(ss, date, '|'); getline(ss, status, '|');
            if (!status.empty() && status.back() == '\r') status.pop_back();
            
            if (!pid.empty()) {
                string cleanAmt = "";
                for (char c : amtStr) if (isdigit((unsigned char)c) || c == '.') cleanAmt += c;
                double amount = cleanAmt.empty() ? 0.0 : stod(cleanAmt);
                list.push_back(PaymentRecord(pid, mid, amount, date, status));
            }
        }
        file.close();
    } catch (...) {}
}

#endif