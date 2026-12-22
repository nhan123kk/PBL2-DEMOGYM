#ifndef ACCOUNT_H
#define ACCOUNT_H

#include "Member.h"

enum Role { ADMIN, STAFF };

class Account : public GymEntity {
private:
    string username;
    string password;
    Role role;

public:
    Account(string u = "", string p = "", Role r = STAFF) 
        : username(u), password(p), role(r) {}

    string getUsername() const { return username; }
    string getPassword() const { return password; }
    Role getRole() const { return role; }

    bool isAdmin() const { return role == ADMIN; }
    bool isStaff() const { return role == STAFF; }
    void setPassword(const string& newPass) { password = newPass; }

    string toFileString() const override {
        return username + "|" + password + "|" + (isAdmin() ? "0" : "1");
    }
};

#endif