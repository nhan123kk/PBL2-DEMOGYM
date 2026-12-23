#ifndef MEMBER_SERVICE_H
#define MEMBER_SERVICE_H

#include "../Models/GymModels.h"
#include "ServiceResult.h"
#include "../Models/MembershipPlan.h"
#include <string>

enum class MemberStatus { Active, AlmostExpired, Expired, Pending };

class MemberService {
  public:
    static void ClearUndo();
    static int RemainingDays(const Member &member);
    static MemberStatus GetStatus(const Member &member);
    static int GetPlanMonths(const std::string &plan);
    static std::string GenerateNextId(const GymList<Member> &memberList);
    static GymList<int> SearchAndFilter(const GymList<Member> &memberList, const std::string &keyword,
                                        bool active, bool almost, bool expired, bool pending = true);
    static ServiceResult AddMember(GymList<Member> &memberList, GymList<PaymentRecord> &payList,
                                   const std::string &id, const std::string &name,
                                   const std::string &phone, const std::string &plan);
    static ServiceResult EditMember(GymList<Member> &memberList, GymList<PaymentRecord> &payList,
                                    int index, const std::string &id, const std::string &name,
                                    const std::string &phone, const std::string &plan);
    static ServiceResult DeleteMember(GymList<Member> &memberList, GymList<PaymentRecord> &payList,
                                      int index);
    static ServiceResult RestoreMember(GymList<Member> &memberList, GymList<PaymentRecord> &payList);
    static ServiceResult RenewPlan(GymList<Member> &memberList, GymList<PaymentRecord> &payList,
                                   int index, const std::string &newPlan);
};

#endif