#pragma once
#include "AccountManager.h"
#include "../Models/Visit.h"
#include "../algorithm/MemberIndex.h"
#include <vector>

// BLL sở hữu danh sách. UI chỉ đọc dữ liệu và gửi yêu cầu thay đổi.
class GymApp {
    AccountManager accountManager;
    GymList<Member> members;
    GymList<PersonalTrainer> trainers;
    GymList<GymClass> classes;
    GymList<Equipment> equipment;
    GymList<PaymentRecord> payments;
    MemberIndex indexById;
    GymList<Visit> visits;
    string lastDay;
    Equipment removedEquipment;
    int removedIndex = -1;

  public:
    void start();
    void logout();
    AccountManager &accounts() { return accountManager; }
    const GymList<Member> &getMembers() const;
    const GymList<PersonalTrainer> &getTrainers() const;
    const GymList<GymClass> &getClasses() const;
    const GymList<Equipment> &getEquipment() const;
    const GymList<PaymentRecord> &getPayments() const;
    ServiceResult AddMember(const std::string &id, const std::string &name,
        const std::string &phone, const std::string &plan);
    ServiceResult EditMember(int index, const std::string &id, const std::string &name,
        const std::string &phone, const std::string &plan);
    ServiceResult DeleteMember(int index);
    ServiceResult RestoreMember();
    ServiceResult RenewPlan(int index, const std::string &newPlan);
    ServiceResult SavePT(bool isEdit, int index, const std::string &id, const std::string &name,
        const std::string &phone, const std::string &specialty, const std::string &shift, bool available = true);
    ServiceResult DeletePT(int index);
    void StepDate(int &day, int &month, int &year, int offset);
    ServiceResult SaveClass(bool isEdit, int index, const std::string &dateStr,
        const std::string &timeStr, const std::string &className, const std::string &trainer,
        const std::string &room, const std::string &status, int &outDay, int &outMonth,
        int &outYear);
    void DeleteClass(int index);
    ServiceResult SaveEquipment(bool isEdit, int index, const std::string &id,
        const std::string &name, const std::string &type, const std::string &qty,
        const std::string &status);
    void DeleteEquipment(int index);
    void RestoreEquipment();
    void refreshDay();
    ServiceResult ConfirmPayment(int index);
    ServiceResult CancelPayment(int index, const string &reason);
    ServiceResult RecordVisit(const string &id, bool arriving);
    bool inside(const string &id) const;
    int insideCount() const;
    const GymList<Visit> &getVisits() const;
    vector<string> history() const;
};
