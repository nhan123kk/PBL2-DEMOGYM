#ifndef STRING_PARSING_H
#define STRING_PARSING_H

#include <string>
#include <cctype>
#include "DateCalculation.h"

using namespace std;

inline string ExtractDatePartAlgo(const string& rawTimeSlot) {
    size_t pos = rawTimeSlot.find('#');
    if (pos != string::npos) return rawTimeSlot.substr(0, pos);
    return GetTodayDateString();
}

inline string ExtractTimePartAlgo(const string& rawTimeSlot) {
    size_t pos = rawTimeSlot.find('#');
    if (pos != string::npos) return rawTimeSlot.substr(pos + 1);
    return rawTimeSlot;
}

inline float ParseTimeSlotAlgo(const string& rawT, bool isEnd) {
    string t = ExtractTimePartAlgo(rawT);
    size_t dash = t.find('-');
    string part = (dash != string::npos) ? (isEnd ? t.substr(dash + 1) : t.substr(0, dash)) : t;

    int h = 0, m = 0;
    string num = "";
    bool isMin = false;
    for (char c : part) {
        if (isdigit((unsigned char)c)) num += c;
        else if (c == ':') {
            if (!num.empty()) h = stoi(num);
            num = "";
            isMin = true;
        }
    }
    if (!num.empty() && isMin) m = stoi(num);
    else if (!num.empty() && !isMin) h = stoi(num);

    if (h < 5) h = 5;
    if (h > 23) h = 23;
    return h + (m / 60.0f);
}

// BỔ SUNG: Thuật toán định dạng tiền tệ Việt Nam (VD: 5000000 -> "5.000.000 đ")
inline string FormatCurrencyAlgo(double amount) {
    long long int amt = (long long int)amount;
    string str = to_string(amt);
    string res = "";
    int n = (int)str.length();
    for (int i = 0; i < n; i++) {
        res += str[i];
        if ((n - 1 - i) % 3 == 0 && i != n - 1) res += ".";
    }
    return res + " đ";
}

#endif