#pragma once
#include "../Models/Account.h"
#include "ServiceResult.h"

bool IsLoggedIn();
bool IsAdmin();
string CurrentUsername();
void RequireAccess(bool admin = false);

class AccountManager {
    friend class GymApp;
    void loadFromFile();
    GymList<Account> accounts;

  public:
    AccountManager() = default;
    AccountManager(const AccountManager &) = delete;
    AccountManager &operator=(const AccountManager &) = delete;
    ~AccountManager() { logout(); }
    bool login(const string &username, const string &password);
    void logout();
    ServiceResult changePassword(const string &oldPass, const string &newPass, const string &confirmPass);
};
