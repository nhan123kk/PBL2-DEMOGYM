#include "PTService.h"

std::string PTService::GenerateNextId(const GymList<PersonalTrainer>& ptList) {
    return GenerateNextEntityIdAlgo(ptList, "PT", 3);
}

GymList<int> PTService::SearchPTs(const GymList<PersonalTrainer>& ptList, const std::string& keyword) {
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

ServiceResult PTService::SavePT(GymList<PersonalTrainer>& ptList, bool isEdit, int index,
                                const std::string& id, const std::string& name,
                                const std::string& phone, const std::string& specialty,
                                const std::string& shift) {
    if (name.empty() || phone.empty())
        return { false, "Vui lòng nhập đầy đủ Họ Tên và SĐT!" };
    if (!Person::isValidPhone(phone))
        return { false, "SĐT phải gồm 10 số (đầu 03, 05, 07, 08, 09)!" };
    if (IsDuplicatePhoneAlgo(ptList, phone, isEdit ? index : -1))
        return { false, "SĐT này đã trùng với một PT khác!" };

    PersonalTrainer pt(id, name, phone, specialty, shift, "Hoạt động");
    if (isEdit && index >= 0 && index < ptList.size()) {
        ptList.erase(index);
        ptList.insert(index, pt);
    } else {
        ptList.push_back(pt);
    }
    ptList.saveToFile("data/pt.txt");
    return { true, "Lưu thông tin PT thành công!" };
}

void PTService::DeletePT(GymList<PersonalTrainer>& ptList, int index) {
    if (index < 0 || index >= ptList.size()) return;
    ptList.erase(index);
    ptList.saveToFile("data/pt.txt");
}