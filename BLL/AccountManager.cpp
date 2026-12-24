#include "AccountManager.h"
#include "PasswordSecurity.h"
#include "../DAL/FileLoader.h"

// Ứng dụng desktop chỉ có một phiên đăng nhập tại một thời điểm.
namespace {
    Account *currentUser = nullptr;
}
bool IsLoggedIn() { return currentUser != nullptr; }
bool IsAdmin() { return IsLoggedIn() && currentUser->isAdmin(); }
string CurrentUsername() { return IsLoggedIn() ? currentUser->getUsername() : ""; }
void RequireAccess(bool admin) {
    if (!IsLoggedIn() || (admin && !IsAdmin()))
        throw runtime_error("Khong du quyen");
}

void AccountManager::logout() {
    currentUser = nullptr;
    Store::actor = "SYSTEM";
}

void AccountManager::loadFromFile() {
    logout();
    GymList<Account> loaded;
    LoadAccounts(loaded);

    // Chuyển dữ liệu từ phiên bản cũ khi mở lần đầu.
    if (Store::legacy) {
        for (Account &account : loaded)
            account.setPassword(PasswordSecurity::hashPassword(account.getPassword()));
    }
    accounts.swap(loaded);
}

bool AccountManager::login(const string &username, const string &password) {
    logout();
    for (Account &account : accounts) {
        if (account.getUsername() != username)
            continue;
        if (!PasswordSecurity::verify(password, account.getPassword()))
            return false;

        currentUser = &account;
        Store::actor = username;
        return true;
    }
    return false;
}

ServiceResult AccountManager::changePassword(const string &oldPass, const string &newPass,
                                             const string &confirmPass) {
    if (!IsAdmin() || !PasswordSecurity::verify(oldPass, currentUser->getPassword()))
        return {false, "Mật khẩu cũ sai."};
    if (newPass != confirmPass || !PasswordSecurity::isValid(newPass))
        return {false, "Dùng 8-63 ký tự ASCII và xác nhận trùng khớp."};

    for (int i = 0; i < accounts.size(); i++) {
        if (&accounts[i] != currentUser)
            continue;

        // Lưu bản sao trước để giữ nguyên tài khoản nếu ghi tệp thất bại.
        GymList<Account> updated = accounts;
        updated[i].setPassword(PasswordSecurity::hashPassword(newPass));
        Store::install("accounts", accounts, updated);
        currentUser = &accounts[i];
        return {true, "Đã đổi mật khẩu."};
    }
    return {false, "Tài khoản không tồn tại."};
}

std::uint64_t DataRevision() { return Store::revision; }
