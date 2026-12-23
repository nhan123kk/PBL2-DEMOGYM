#ifndef LINEAR_SEARCH_H
#define LINEAR_SEARCH_H

#include <string>
#include "DynamicArray.h"
using namespace std;

inline bool ContainsSubstringAlgo(const string &source, const string &keyword) {
    if (keyword.empty())
        return true;
    return source.find(keyword) != string::npos;
}

template <class PersonType>
inline bool IsDuplicatePhoneAlgo(const GymList<PersonType> &list, const string &phoneStr,
                                 int ignoreIndex = -1) {
    for (int i = 0; i < list.size(); i++) {
        if (i == ignoreIndex)
            continue;
        if (list[i].getPhone() == phoneStr)
            return true;
    }
    return false;
}

// BỔ SUNG: Thuật toán Lọc Thiết bị theo Danh mục
template <class EquipmentType>
inline GymList<int> FilterEquipmentByTypeAlgo(const GymList<EquipmentType> &eqList,
                                              const string &currentFilter) {
    GymList<int> filteredIndices;
    for (int i = 0; i < eqList.size(); i++) {
        string type = eqList[i].getType();
        bool match = (currentFilter == "Tất cả") || (type == currentFilter) ||
                     (currentFilter == "Phụ kiện & Khác" &&
                      (type == "Phụ kiện Gym" || type == "Khác" || type == "Phụ kiện & Khác"));
        if (match)
            filteredIndices.push_back(i);
    }
    return filteredIndices;
}

// BỔ SUNG: Thuật toán Tìm kiếm Hóa đơn theo Mã GD hoặc Tên HV
template <class PaymentType>
inline GymList<int> SearchPaymentsAlgo(const GymList<PaymentType> &payList, const string &searchStr) {
    GymList<int> filteredIndices;
    for (int i = 0; i < payList.size(); i++) {
        if (ContainsSubstringAlgo(payList[i].getMemberName(), searchStr) ||
            ContainsSubstringAlgo(payList[i].getMemberId(), searchStr) ||
            ContainsSubstringAlgo(payList[i].getPaymentId(), searchStr)) {
            filteredIndices.push_back(i);
        }
    }
    return filteredIndices;
}

#endif
