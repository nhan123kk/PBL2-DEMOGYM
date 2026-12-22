#ifndef PT_SERVICE_H
#define PT_SERVICE_H

#include "Member.h"
#include "ServiceResult.h"
#include <string>

class PTService {
public:
    static std::string GenerateNextId(const GymList<PersonalTrainer>& ptList);
    static GymList<int> SearchPTs(const GymList<PersonalTrainer>& ptList, const std::string& keyword);
    static ServiceResult SavePT(GymList<PersonalTrainer>& ptList, bool isEdit, int index,
                                const std::string& id, const std::string& name,
                                const std::string& phone, const std::string& specialty,
                                const std::string& shift);
    static void DeletePT(GymList<PersonalTrainer>& ptList, int index);
};

#endif