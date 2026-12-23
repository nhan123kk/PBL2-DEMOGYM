#include "GymApp.h"
#include "../DAL/FileLoader.h"
#include "MemberService.h"
#include "PTService.h"
#include "ScheduleService.h"
#include "EquipmentService.h"
#include "PaymentService.h"

void GymApp::logout() {
    accountManager.logout();
    MemberService::ClearUndo();
    removedIndex = -1;
}

void GymApp::start() {
    logout();
    Store::lockDatabase();
    Store::init();
    if (hasLedger() && (Store::legacy || !Store::fs::exists(Store::path("audit")) ||
                        !Store::fs::exists(Store::path("visits"))))
        throw runtime_error("Thieu file du lieu. Hay khoi phuc ca thu muc data.");
    if (!hasLedger() && (Store::fs::exists(Store::path("visits")) ||
                         Store::fs::exists(Store::path("audit"))))
        throw runtime_error("Thieu registrations.txt");
    accountManager.loadFromFile();
    LoadMembers(members);
    LoadPT(trainers);
    LoadSchedule(classes);
    ScheduleService::RecognizeOldSample(classes);
    LoadEquipment(equipment);
    LoadPayments(payments, &members);
    ValidateLinks(members, payments, trainers, classes);

    bool migrate = !hasLedger();
    PaymentService::Prepare(members,payments,migrate);
    if (migrate) CreateLedger(members,payments,classes,accountManager.accounts);
    LoadVisits(visits,members);
    RegistrationDates(members);
    indexById.build(members);
    lastDay = GetTodayDateString();
}

const GymList<Member> &GymApp::getMembers() const {
    RequireAccess();
    return members;
}

const GymList<PersonalTrainer> &GymApp::getTrainers() const {
    RequireAccess();
    return trainers;
}

const GymList<GymClass> &GymApp::getClasses() const {
    RequireAccess();
    return classes;
}

const GymList<Equipment> &GymApp::getEquipment() const {
    RequireAccess();
    return equipment;
}

const GymList<PaymentRecord> &GymApp::getPayments() const {
    RequireAccess();
    return payments;
}

ServiceResult GymApp::AddMember(const std::string &id, const std::string &name,
        const std::string &phone, const std::string &plan) {
    ServiceResult result = MemberService::AddMember(members, payments, id, name, phone, plan);
    if (result.success) indexById.build(members);
    return result;
}

ServiceResult GymApp::EditMember(int index, const std::string &id, const std::string &name,
        const std::string &phone, const std::string &plan) {
    return MemberService::EditMember(members, payments, index, id, name, phone, plan);
}

ServiceResult GymApp::DeleteMember(int index) {
    RequireAccess(true);
    if (Store::validIndex(members,index) && inside(members[index].getId()))
        return {false,"Hãy check-out trước."};
    ServiceResult result = MemberService::DeleteMember(members, payments, index);
    if (result.success) indexById.build(members);
    return result;
}

ServiceResult GymApp::RestoreMember() {
    ServiceResult result = MemberService::RestoreMember(members, payments);
    if (result.success) indexById.build(members);
    return result;
}

ServiceResult GymApp::RenewPlan(int index, const std::string &newPlan) {
    return MemberService::RenewPlan(members, payments, index, newPlan);
}

ServiceResult GymApp::SavePT(bool isEdit, int index, const std::string &id,
        const std::string &name, const std::string &phone, const std::string &specialty,
        const std::string &shift, bool available) {
    RequireAccess(true);
    if (isEdit && Store::validIndex(trainers,index)) {
        const PersonalTrainer &old = trainers[index];
        PersonalTrainer proposed(id,name,phone,specialty,shift,available ? "Hoạt động" : "Tạm nghỉ");
        for (const GymClass &c : classes) {
            string ref=c.getTrainerName();
            if (ref!=id && ref!=old.getName() && ref!="HLV "+old.getName()) continue;
            string date = ExtractDatePartAlgo(c.getTimeSlot());
            if (c.getStatus() == "Đã hủy") continue;
            if (date != ScheduleService::TemplateDate &&
                (c.getStatus() == "Đã kết thúc" || DateKey(date) < DateKey(GetTodayDateString()))) continue;
            if ((ref!=id && name!=old.getName()) ||
                !ScheduleService::CanTeach(proposed,c.getClassName(),c.getRoom(),ExtractTimePartAlgo(c.getTimeSlot())))
                return {false,"Cần chuyển lớp đang phụ trách trước."};
        }
    }
    return PTService::SavePT(trainers,isEdit,index,id,name,phone,specialty,shift,available);
}

ServiceResult GymApp::DeletePT(int index) {
    return PTService::DeletePT(classes, trainers, index);
}

void GymApp::StepDate(int &day, int &month, int &year, int offset) {
    ScheduleService::StepDate(day, month, year, offset);
}

ServiceResult GymApp::SaveClass(bool isEdit, int index, const std::string &dateStr,
        const std::string &timeStr, const std::string &className, const std::string &trainer,
        const std::string &room, const std::string &status, int &outDay, int &outMonth,
        int &outYear) {
    return ScheduleService::SaveClass(trainers, classes, isEdit, index, dateStr, timeStr,
        className, trainer, room, status, outDay, outMonth, outYear);
}

void GymApp::DeleteClass(int index) {
    ScheduleService::DeleteClass(classes, index);
}

ServiceResult GymApp::SaveEquipment(bool isEdit, int index, const std::string &id,
        const std::string &name, const std::string &type, const std::string &qty,
        const std::string &status) {
    return EquipmentService::SaveEquipment(equipment, isEdit, index, id, name, type, qty, status);
}

void GymApp::DeleteEquipment(int index) {
    RequireAccess(true);
    if (index < 0 || index >= equipment.size())
        return;
    removedEquipment = equipment[index];
    removedIndex = index;
    EquipmentService::DeleteEquipment(equipment, index);
}

void GymApp::RestoreEquipment() {
    RequireAccess(true);
    if (removedIndex < 0)
        return;
    EquipmentService::RestoreEquipment(equipment, removedIndex, removedEquipment);
    removedIndex = -1;
}


void GymApp::refreshDay() {
    string today = GetTodayDateString();
    if (lastDay == today) return;
    PaymentService::Prepare(members,payments,false);
    lastDay = today;
}

ServiceResult GymApp::ConfirmPayment(int i) {
    return PaymentService::Confirm(members,payments,i);
}

ServiceResult GymApp::CancelPayment(int i,const string &reason) {
    RequireAccess(true);
    if (Store::validIndex(payments,i) && payments[i].paid() && inside(payments[i].getMemberId()))
        return {false,"Hãy check-out trước."};
    return PaymentService::Cancel(members,payments,i,reason);
}

const GymList<Visit> &GymApp::getVisits() const {
    RequireAccess();
    return visits;
}

vector<string> GymApp::history() const {
    RequireAccess(true);
    return ReadHistory();
}

bool GymApp::inside(const string &id) const {
    RequireAccess();
    for (int i=visits.size()-1;i>=0;--i)
        if (visits[i].memberId==id) return visits[i].open();
    return false;
}

int GymApp::insideCount() const {
    RequireAccess();
    int count=0;
    for (const Visit &v : visits) if (v.open()) count++;
    return count;
}

ServiceResult GymApp::RecordVisit(const string &id,bool arriving) {
    RequireAccess();
    refreshDay();
    int i = indexById.find(members,id);
    if (i<0) return {false,"Sai mã hội viên."};
    if (inside(id)==arriving)
        return {false,arriving ? "Đã check-in." : "Chưa check-in."};
    GymList<Visit> next = visits;
    string now = Store::timestamp();
    if (arriving) {
        MemberStatus status=MemberService::GetStatus(members[i]);
        if (status==MemberStatus::Pending) return {false,"Cần thanh toán trước."};
        if (status==MemberStatus::Expired) return {false,"Gói chưa có hiệu lực hoặc đã hết hạn."};
        next.push_back({id,now,"-"});
    } else {
        for (int j=next.size()-1;j>=0;--j)
            if (next[j].memberId==id && next[j].open()) {
                string first=next[j].arrival;
                int start=DateKey(first.substr(0,10)), end=DateKey(now.substr(0,10));
                if (start>end || (start==end && first.substr(11)>now.substr(11)))
                    return {false,"Kiểm tra giờ hệ thống."};
                next[j].departure=now;
                break;
            }
    }
    Store::commit({{"visits",Store::encode(next)}},{},(arriving ? "IN " : "OUT ")+id);
    visits.swap(next);
    return {true,members[i].getName() + (arriving ? " đã vào phòng." : " đã ra về.")};
}
