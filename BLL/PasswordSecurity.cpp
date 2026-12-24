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
#include "PasswordSecurity.h"
#include <iomanip>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace PasswordSecurity {
namespace {
string hexBytes(const unsigned char bytes[], int count) {
    ostringstream out;
    for (int i = 0; i < count; i++)
        out << hex << setw(2) << setfill('0') << int(bytes[i]);
    return out.str();
}
string derive(const string &password, string salt) {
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
} // namespace

// Mỗi mật khẩu mới được lưu cùng một salt ngẫu nhiên.
string hashPassword(const string &password) {
    return derive(password, "");
}

// Khi đăng nhập, dùng lại salt đã lưu để kiểm tra mật khẩu.
bool verify(const string &password, const string &stored) {
    if (stored.size() != 104 || stored.compare(0, 7, "pbkdf2$") != 0 || stored[39] != '$')
        return false;

    const string candidate = derive(password, stored.substr(7, 32));
    unsigned diff = 0;
    for (size_t i = 0; i < stored.size(); ++i)
        diff |= stored[i] ^ candidate[i];
    return diff == 0;
}

bool isValid(const string &password) {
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

} // namespace PasswordSecurity
