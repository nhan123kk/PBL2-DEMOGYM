#ifndef ACCOUNT_H
#define ACCOUNT_H

#include "GymModels.h"

enum Role { ADMIN, STAFF };

class Account {
  private:
    string username;
    string password;
    Role role;

  public:
    Account(string u = "", string p = "", Role r = STAFF) : username(u), password(p), role(r) {}

    string getUsername() const { return username; }
    string getPassword() const { return password; }
    Role getRole() const { return role; }

    bool isAdmin() const { return role == ADMIN; }
    bool isStaff() const { return role == STAFF; }
    void setPassword(const string &newPass) { password = newPass; }

};

#endif
