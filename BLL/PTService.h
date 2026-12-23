#ifndef PT_SERVICE_H
#define PT_SERVICE_H

#include "../Models/GymModels.h"
#include "ServiceResult.h"
#include <string>

class PTService {
  public:
    static int FindById(const GymList<PersonalTrainer> &trainers, const std::string &id);
    static std::string GenerateNextId(const GymList<PersonalTrainer> &ptList);
    static GymList<int> SearchPTs(const GymList<PersonalTrainer> &ptList, const std::string &keyword);
    static ServiceResult SavePT(GymList<PersonalTrainer> &ptList, bool isEdit, int index,
                                const std::string &id, const std::string &name, const std::string &phone,
                                const std::string &specialty, const std::string &shift, bool available = true);
    static ServiceResult DeletePT(const GymList<GymClass> &classes, GymList<PersonalTrainer> &ptList,
                                  int index);
};

#endif