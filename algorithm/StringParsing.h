#ifndef STRING_PARSING_H
#define STRING_PARSING_H

#include <string>
#include <cctype>
#include "Validation.h"

using namespace std;

inline string ExtractDatePartAlgo(const string &rawTimeSlot) {
    size_t pos = rawTimeSlot.find('#');
    if (pos != string::npos)
        return rawTimeSlot.substr(0, pos);
    return "";
}

inline string ExtractTimePartAlgo(const string &rawTimeSlot) {
    size_t pos = rawTimeSlot.find('#');
    if (pos != string::npos)
        return rawTimeSlot.substr(pos + 1);
    return rawTimeSlot;
}

inline float ParseTimeSlotAlgo(const string &rawT, bool isEnd) {
    string t = ExtractTimePartAlgo(rawT);
    if (!InputRules::slot(t))
        return -1;
    return InputRules::minutes(t.substr(isEnd ? 8 : 0, 5)) / 60.0f;
}
// BỔ SUNG: Thuật toán định dạng tiền tệ Việt Nam (VD: 5000000 -> "5.000.000 đ")
inline string FormatCurrencyAlgo(long long amount) {
    long long int amt = (long long int)amount;
    string str = to_string(amt);
    string res = "";
    int n = (int)str.length();
    for (int i = 0; i < n; i++) {
        res += str[i];
        if ((n - 1 - i) % 3 == 0 && i != n - 1)
            res += ".";
    }
    return res + " đ";
}

#endif