#ifndef LINEAR_SEARCH_H
#define LINEAR_SEARCH_H

#include <string>
#include "DynamicArray.h"
using namespace std;

inline bool ContainsSubstringAlgo(const string& source, const string& keyword) {
    if (keyword.empty()) return true;
    return source.find(keyword) != string::npos;
}

template <class MemberType>
inline GymList<int> SearchAndFilterMembersAlgo(
    const GymList<MemberType>& memberList,
    const string& searchStr,
    bool filterActive,
    bool filterAlmost,
    bool filterExpired) 
{
    GymList<int> filteredIndices;
    for (int i = 0; i < memberList.size(); i++) {
        bool matchSearch = ContainsSubstringAlgo(memberList[i].getName(), searchStr) ||
                           ContainsSubstringAlgo(memberList[i].getId(), searchStr) ||
                           ContainsSubstringAlgo(memberList[i].getPhone(), searchStr);
        if (!matchSearch) continue;

        int dLeft = memberList[i].getRemainingDays();
        bool activeFlag = memberList[i].getIsActive();
        bool isAct = (activeFlag && dLeft > 15);
        bool isAlm = (activeFlag && dLeft > 0 && dLeft <= 15);
        bool isExp = (!activeFlag || dLeft <= 0);

        if ((isAct && filterActive) || (isAlm && filterAlmost) || (isExp && filterExpired)) {
            filteredIndices.push_back(i);
        }
    }
    return filteredIndices;
}

template <class PersonType>
inline bool IsDuplicatePhoneAlgo(const GymList<PersonType>& list, const string& phoneStr, int ignoreIndex = -1) {
    for (int i = 0; i < list.size(); i++) {
        if (i == ignoreIndex) continue;
        if (list[i].getPhone() == phoneStr) return true;
    }
    return false;
}

// BỔ SUNG: Thuật toán Lọc Thiết bị theo Danh mục
template <class EquipmentType>
inline GymList<int> FilterEquipmentByTypeAlgo(const GymList<EquipmentType>& eqList, const string& currentFilter) {
    GymList<int> filteredIndices;
    for (int i = 0; i < eqList.size(); i++) {
        string type = eqList[i].getType();
        bool match = (currentFilter == "Tất cả") || (type == currentFilter) ||
                     (currentFilter == "Phụ kiện & Khác" && (type == "Phụ kiện Gym" || type == "Khác"));
        if (match) filteredIndices.push_back(i);
    }
    return filteredIndices;
}

// BỔ SUNG: Thuật toán Tìm kiếm Hóa đơn theo Mã GD hoặc Tên HV
template <class PaymentType>
inline GymList<int> SearchPaymentsAlgo(const GymList<PaymentType>& payList, const string& searchStr) {
    GymList<int> filteredIndices;
    for (int i = 0; i < payList.size(); i++) {
        if (ContainsSubstringAlgo(payList[i].getMemberId(), searchStr) ||
            ContainsSubstringAlgo(payList[i].getPaymentId(), searchStr)) {
            filteredIndices.push_back(i);
        }
    }
    return filteredIndices;
}

// BỔ SUNG: Tra cứu Gói tập của Hội viên
template <class MemberType>
inline string FindMemberPlanByNameAlgo(const GymList<MemberType>& memberList, const string& memberName) {
    for (int i = 0; i < memberList.size(); i++) {
        if (memberList[i].getName() == memberName) return memberList[i].getType();
    }
    return "Không xác định";
}

#endif