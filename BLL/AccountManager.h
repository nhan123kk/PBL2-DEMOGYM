#ifndef ACCOUNTMANAGER_H
#define ACCOUNTMANAGER_H

#include "Account.h"
#include "ServiceResult.h"

class AccountManager {
private:
    GymList<Account> accounts;

public:
    AccountManager(int initialCapacity = 10) {}
    ~AccountManager() {}

    void loadFromFile();
    void saveToFile();
    void addAccount(string username, string password, Role role);
    Account* login(string username, string password);
    ServiceResult changePassword(Account* user, const string& oldPass, const string& newPass, const string& confirmPass);
};

#endif