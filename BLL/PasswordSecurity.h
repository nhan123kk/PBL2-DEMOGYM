#pragma once
#include <string>

namespace PasswordSecurity {
    bool isValid(const std::string &password);
    std::string hashPassword(const std::string &password);
    bool verify(const std::string &password, const std::string &stored);
}
