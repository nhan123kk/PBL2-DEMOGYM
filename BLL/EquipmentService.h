#ifndef EQUIPMENT_SERVICE_H
#define EQUIPMENT_SERVICE_H

#include "../Models/GymModels.h"
#include "ServiceResult.h"
#include <string>

struct EquipmentStats {
    int all = 0, cardio = 0, strength = 0, freeWeight = 0, accessory = 0;
};

class EquipmentService {
  public:
    static std::string GenerateNextId(const GymList<Equipment> &eqList);
    static EquipmentStats GetStats(const GymList<Equipment> &eqList);
    static GymList<int> FilterByType(const GymList<Equipment> &eqList, const std::string &filterType);
    static ServiceResult SaveEquipment(GymList<Equipment> &eqList, bool isEdit, int index,
                                       const std::string &id, const std::string &name,
                                       const std::string &type, const std::string &qty,
                                       const std::string &status);
    static void DeleteEquipment(GymList<Equipment> &eqList, int index);
    static void RestoreEquipment(GymList<Equipment> &eqList, int index, const Equipment &eq);
};

#endif