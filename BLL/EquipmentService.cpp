#include "../algorithm/LinearSearch.h"
#include "AccountManager.h"
#include "../DAL/FileLoader.h"
#include "EquipmentService.h"

std::string EquipmentService::GenerateNextId(const GymList<Equipment> &eqList) {
    return Store::next("TB");
}

EquipmentStats EquipmentService::GetStats(const GymList<Equipment> &eqList) {
    EquipmentStats st;

    for (int i = 0; i < eqList.size(); i++) {
        int qty = stoi(eqList[i].getQuantity());
        st.all += qty;
        if (eqList[i].getType() == "Máy Cardio")
            st.cardio += qty;
        else if (eqList[i].getType() == "Máy tập Cơ")
            st.strength += qty;
        else if (eqList[i].getType() == "Tạ tự do")
            st.freeWeight += qty;
        else
            st.accessory += qty;
    }
    return st;
}

GymList<int> EquipmentService::FilterByType(const GymList<Equipment> &eqList,
                                            const std::string &filterType) {
    return FilterEquipmentByTypeAlgo(eqList, filterType);
}

ServiceResult EquipmentService::SaveEquipment(GymList<Equipment> &eqList, bool isEdit, int index,
                                              const std::string &id, const std::string &name,
                                              const std::string &type, const std::string &qty,
                                              const std::string &status) {
    RequireAccess(!isEdit);
    if (!InputRules::text(name))
        return {false, "Vui long nhap Ten thiet bi!"};

    if (!InputRules::text(type) || !InputRules::text(status) || !InputRules::quantity(qty))
        return {false, "Số lượng từ 1 đến 999999."};
    if (status!="Đang hoạt động" && status!="Cần bảo trì" && status!="Đã hỏng/Thanh lý")
        return {false,"Trạng thái thiết bị không hợp lệ."};
    Equipment item(id, name, type, qty, status);
    GymList<Equipment> next = eqList;
    if (isEdit) {
        if (!Store::validIndex(next, index) || id != next[index].getId())
            return {false, "Bản ghi đã thay đổi."};
        const Equipment &old = next[index];
        if (!IsAdmin() && (old.getName()!=name || old.getQuantity()!=qty || old.getType()!=type))
            return {false,"Staff chỉ được sửa trạng thái."};
        next[index] = item;
    } else {
        if (id != GenerateNextId(next))
            return {false, "Mã không hợp lệ."};
        next.push_back(item);
    }
    if (isEdit)
        Store::install("equipment", eqList, next);
    else
        Store::install("equipment", eqList, next, {id});
    return {true, "Đã lưu."};
}
void EquipmentService::DeleteEquipment(GymList<Equipment> &eqList, int index) {
    RequireAccess(true);
    if (index < 0 || index >= eqList.size())
        return;
    GymList<Equipment> next = eqList;
    next.erase(index);
    Store::install("equipment", eqList, next);
}

void EquipmentService::RestoreEquipment(GymList<Equipment> &eqList, int index, const Equipment &eq) {
    RequireAccess(true);
    if (Store::findId(eqList, eq.getId()) >= 0)
        return;
    GymList<Equipment> next = eqList;
    if (index >= 0 && index <= next.size())
        next.insert(index, eq);
    else
        next.push_back(eq);
    Store::install("equipment", eqList, next);
}
