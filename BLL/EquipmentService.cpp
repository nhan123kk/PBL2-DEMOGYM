#include "EquipmentService.h"

std::string EquipmentService::GenerateNextId(const GymList<Equipment>& eqList) {
    return GenerateNextEquipmentIdAlgo(eqList);
}

EquipmentStats EquipmentService::GetStats(const GymList<Equipment>& eqList) {
    EquipmentStats st;
    st.all = eqList.size();
    for (int i = 0; i < eqList.size(); i++) {
        if (eqList[i].getType() == "Máy Cardio") st.cardio++;
        else if (eqList[i].getType() == "Máy tập Cơ") st.strength++;
        else if (eqList[i].getType() == "Tạ tự do") st.freeWeight++;
        else st.accessory++;
    }
    return st;
}

GymList<int> EquipmentService::FilterByType(const GymList<Equipment>& eqList, const std::string& filterType) {
    return FilterEquipmentByTypeAlgo(eqList, filterType);
}

ServiceResult EquipmentService::SaveEquipment(GymList<Equipment>& eqList, bool isEdit, int index,
                                              const std::string& id, const std::string& name,
                                              const std::string& type, const std::string& qty,
                                              const std::string& status) {
    if (name.empty()) return { false, "Vui long nhap Ten thiet bi!" };

    Equipment item(id, name, type, qty, status);
    if (isEdit && index >= 0 && index < eqList.size()) {
        eqList.erase(index);
        eqList.insert(index, item);
    } else {
        eqList.push_back(item);
    }
    eqList.saveToFile("data/equipment.txt");
    return { true, "Lưu thiết bị thành công!" };
}

void EquipmentService::DeleteEquipment(GymList<Equipment>& eqList, int index) {
    if (index < 0 || index >= eqList.size()) return;
    eqList.erase(index);
    eqList.saveToFile("data/equipment.txt");
}

void EquipmentService::RestoreEquipment(GymList<Equipment>& eqList, int index, const Equipment& eq) {
    if (index >= 0 && index <= eqList.size()) eqList.insert(index, eq);
    else eqList.push_back(eq);
    eqList.saveToFile("data/equipment.txt");
}