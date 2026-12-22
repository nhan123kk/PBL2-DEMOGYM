#include "AccountManager.h"
#include <fstream>
#include <sstream>

void AccountManager::addAccount(string username, string password, Role role) {
    accounts.push_back(Account(username, password, role));
}

Account* AccountManager::login(string username, string password) {
    for (int i = 0; i < accounts.size(); ++i) {
        if (accounts[i].getUsername() == username && accounts[i].getPassword() == password) {
            return &accounts[i];
        }
    }
    return nullptr;
}

void AccountManager::loadFromFile() {
    accounts.clear();
    ifstream file("data/accounts.txt");
    if (!file.is_open()) {
        addAccount("admin", "123456", ADMIN);
        addAccount("staff", "123", STAFF);
        saveToFile();
        return;
    }
    string line, u, p, rStr;
    while (getline(file, line)) {
        stringstream ss(line);
        getline(ss, u, '|'); getline(ss, p, '|'); getline(ss, rStr, '|');
        if (!rStr.empty() && rStr.back() == '\r') rStr.pop_back(); // Tránh lỗi ký tự \r trên Windows
        if (!u.empty()) addAccount(u, p, (rStr == "0") ? ADMIN : STAFF);
    }
}    

void AccountManager::saveToFile() {
    accounts.saveToFile("data/accounts.txt");
}

ServiceResult AccountManager::changePassword(Account* user, const string& oldPass, const string& newPass, const string& confirmPass) {
    if (user == nullptr) return { false, "Chưa đăng nhập!" };
    if (oldPass.empty() || newPass.empty() || confirmPass.empty())
        return { false, "Vui lòng nhập đầy đủ thông tin!" };
    if (oldPass != user->getPassword())
        return { false, "Mật khẩu hiện tại không đúng!" };
    if (newPass != confirmPass)
        return { false, "Xác nhận mật khẩu không khớp!" };

    user->setPassword(newPass);
    saveToFile();
    return { true, "Đổi mật khẩu thành công!" };
}