#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_ME
#include <windows.h>
#include <bcrypt.h>
#else
#include <openssl/evp.h>
#include <openssl/rand.h>
#endif
#include "AccountManager.h"
#include "../DAL/FileLoader.h"

// Các hàm xử lý mật khẩu chỉ dùng trong file này.
namespace {
string hexBytes(const unsigned char bytes[], int count) {
    ostringstream out;
    for (int i = 0; i < count; i++)
        out << hex << setw(2) << setfill('0') << int(bytes[i]);
    return out.str();
}
string derive(const string &password, string salt = "") {
    unsigned char key[32] = {};
    if (salt.empty()) {
        unsigned char random[16] = {};
#ifdef _WIN32
        if (BCryptGenRandom(nullptr, random, sizeof(random), BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0)
            throw runtime_error("RNG");
#else
        if (RAND_bytes(random, sizeof(random)) != 1)
            throw runtime_error("RNG");
#endif
        salt = hexBytes(random, sizeof(random));
    }
#ifdef _WIN32
    BCRYPT_ALG_HANDLE alg = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr,
                                    BCRYPT_ALG_HANDLE_HMAC_FLAG) != 0)
        throw runtime_error("BCrypt");
    auto result =
        BCryptDeriveKeyPBKDF2(alg, (PUCHAR)password.data(), password.size(), (PUCHAR)salt.data(),
                              salt.size(), 600000, key, sizeof(key), 0);
    BCryptCloseAlgorithmProvider(alg, 0);
    if (result != 0)
        throw runtime_error("PBKDF2");
#else
    if (PKCS5_PBKDF2_HMAC(password.data(), password.size(), (const unsigned char *)salt.data(),
                          salt.size(), 600000, EVP_sha256(), sizeof(key), key) != 1)
        throw runtime_error("PBKDF2");
#endif
    return "pbkdf2$" + salt + "$" + hexBytes(key, sizeof(key));
}
bool matches(const Account &user, const string &pass) {
    const string actual = user.getPassword();
    const string candidate = derive(pass, actual.substr(7, 32));
    if (actual.size() != candidate.size())
        return false;
    unsigned diff = 0;
    for (size_t i = 0; i < actual.size(); ++i)
        diff |= actual[i] ^ candidate[i];
    return diff == 0;
}
} // namespace

bool validPassword(const string &password) {
    if (password.size() < 8 || password.size() > 63)
        return false;
    bool hasNonSpace = false;
    for (char c : password) {
        if (c < 32 || c > 126)
            return false;
        if (c != ' ')
            hasNonSpace = true;
    }
    return hasNonSpace;
}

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
void AccountManager::logout() { currentUser = nullptr; Store::actor = "SYSTEM"; }

void AccountManager::loadFromFile() {
    logout();
    GymList<Account> tmp;
    LoadAccounts(tmp);
    if (Store::legacy) {
        for (Account &account : tmp)
            account.setPassword(derive(account.getPassword()));
    }
    accounts.swap(tmp);
}
bool AccountManager::login(const string &username, const string &password) {
    logout();
    for (Account &account : accounts) {
        if (account.getUsername() == username && matches(account, password)) {
            currentUser = &account;
            Store::actor = username;
            return true;
        }
    }
    return false;
}
ServiceResult AccountManager::changePassword(const string &oldPass, const string &newPass,
                                             const string &confirmPass) {
    Account *user = currentUser;
    if (!IsAdmin() || !matches(*user, oldPass))
        return {false, "Mật khẩu cũ sai."};
    if (newPass != confirmPass || !validPassword(newPass))
        return {false, "Dùng 8-63 ký tự ASCII và xác nhận trùng khớp."};
    for (int i = 0; i < accounts.size(); i++)
        if (&accounts[i] == user) {
            GymList<Account> tmp = accounts;
            tmp[i].setPassword(derive(newPass));
            Store::install("accounts", accounts, tmp);
            currentUser = &accounts[i];
            return {true, "Đã đổi mật khẩu."};
        }
    return {false, "Tài khoản không tồn tại."};
}


std::uint64_t DataRevision() { return Store::revision; }
