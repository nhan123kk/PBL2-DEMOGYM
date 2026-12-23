#include "../algorithm/LinearSearch.h"
#include "AccountManager.h"
#include "../DAL/FileLoader.h"
#include "PTService.h"

std::string PTService::GenerateNextId(const GymList<PersonalTrainer> &ptList) {
    return Store::next("PT");
}

GymList<int> PTService::SearchPTs(const GymList<PersonalTrainer> &ptList, const std::string &keyword) {
    GymList<int> result;
    for (int i = 0; i < ptList.size(); i++) {
        if (ContainsSubstringAlgo(ptList[i].getName(), keyword) ||
            ContainsSubstringAlgo(ptList[i].getId(), keyword) ||
            ContainsSubstringAlgo(ptList[i].getSpecialty(), keyword) ||
            ContainsSubstringAlgo(ptList[i].getPhone(), keyword)) {
            result.push_back(i);
        }
    }
    return result;
}

ServiceResult PTService::SavePT(GymList<PersonalTrainer> &ptList, bool isEdit, int index,
                                const std::string &id, const std::string &name, const std::string &phone,
                                const std::string &specialty, const std::string &shift, bool available) {
    RequireAccess(true);
    if (!InputRules::text(name) || phone.empty())
        return {false, "Vui lòng nhập đầy đủ Họ Tên và SĐT!"};
    if (!ValidateVietnamPhone(phone))
        return {false, "SĐT phải gồm 10 số (đầu 03, 05, 07, 08, 09)!"};
    if (IsDuplicatePhoneAlgo(ptList, phone, isEdit ? index : -1))
        return {false, "SĐT này đã trùng với một PT khác!"};

    if (!InputRules::text(shift) || !InputRules::text(specialty))
        return {false, "Chọn ca và chuyên môn."};
    PersonalTrainer pt(id, name, phone, specialty, shift, available ? "Hoạt động" : "Tạm nghỉ");
    GymList<PersonalTrainer> next = ptList;
    if (isEdit) {
        if (!Store::validIndex(next, index) || id != next[index].getId())
            return {false, "Bản ghi đã thay đổi."};
        next[index] = pt;
    } else {
        if (id != GenerateNextId(next))
            return {false, "Mã không hợp lệ."};
        next.push_back(pt);
    }
    if (isEdit)
        Store::install("pt", ptList, next);
    else
        Store::install("pt", ptList, next, {id});
    return {true, "Đã lưu."};
}
ServiceResult PTService::DeletePT(const GymList<GymClass> &classes, GymList<PersonalTrainer> &ptList,
                                  int index) {
    RequireAccess(true);
    if (index < 0 || index >= ptList.size())
        return {false, "PT không tồn tại."};
    for (const GymClass &c : classes)
        if (c.getTrainerName() == ptList[index].getId() || c.getTrainerName()==ptList[index].getName() ||
            c.getTrainerName()=="HLV "+ptList[index].getName())
            return {false, "PT còn lịch. Chuyển hoặc xóa lịch trước."};
    GymList<PersonalTrainer> next = ptList;
    next.erase(index);
    Store::install("pt", ptList, next);
    return {true, "Đã xóa."};
}

int PTService::FindById(const GymList<PersonalTrainer> &trainers, const std::string &id) {
    return Store::findId(trainers, id);
}
