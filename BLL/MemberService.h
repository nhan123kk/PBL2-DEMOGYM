#ifndef MEMBER_SERVICE_H
#define MEMBER_SERVICE_H

#include "Member.h"
#include "ServiceResult.h"
#include <string>

class MemberService {
public:
    static int GetPlanMonths(const std::string& plan);
    static std::string GenerateNextId(const GymList<Member>& memberList);
    static GymList<int> SearchAndFilter(const GymList<Member>& memberList, const std::string& keyword,
                                        bool active, bool almost, bool expired);
    static ServiceResult AddMember(GymList<Member>& memberList, GymList<PaymentRecord>& payList,
                                   const std::string& id, const std::string& name,
                                   const std::string& phone, const std::string& plan);
    static ServiceResult EditMember(GymList<Member>& memberList, GymList<PaymentRecord>& payList,
                                    int index, const std::string& id, const std::string& name,
                                    const std::string& phone, const std::string& plan);
    static void DeleteMember(GymList<Member>& memberList, GymList<PaymentRecord>& payList, int index);
    static void RestoreMember(GymList<Member>& memberList, int index, const Member& member);
    static void RenewPlan(GymList<Member>& memberList, GymList<PaymentRecord>& payList,
                          int index, const std::string& newPlan);
    static void CancelPlan(GymList<Member>& memberList, GymList<PaymentRecord>& payList, int index);
};

#endif