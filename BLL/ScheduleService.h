#ifndef SCHEDULE_SERVICE_H
#define SCHEDULE_SERVICE_H

#include "../Models/GymModels.h"
#include "ServiceResult.h"
#include <string>

class ScheduleService {
  public:
    static constexpr const char *TemplateDate = "22/12/2026";
    static void RecognizeOldSample(GymList<GymClass> &classes);
    static bool IsWeekday(const string &date);
    static string StatusForDate(const GymClass &lesson, const string &date);
    static bool CanTeach(const PersonalTrainer &pt, string name, const string &room, const string &time);
    static std::string FormatDate(int d, int m, int y);
    static void StepDate(int &day, int &month, int &year, int offset);
    static bool HasClassOnDate(const GymList<GymClass> &schList, const std::string &dateStr);
    static GymList<int> GetClassesByDate(const GymList<GymClass> &schList, const std::string &dateStr);
    static ServiceResult SaveClass(const GymList<PersonalTrainer> &pts, GymList<GymClass> &schList,
                                   bool isEdit, int index, const std::string &dateStr,
                                   const std::string &timeStr, const std::string &className,
                                   const std::string &trainer, const std::string &room,
                                   const std::string &status, int &outDay, int &outMonth, int &outYear);
    static void DeleteClass(GymList<GymClass> &schList, int index);
};

#endif