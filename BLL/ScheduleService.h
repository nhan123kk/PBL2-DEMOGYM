#ifndef SCHEDULE_SERVICE_H
#define SCHEDULE_SERVICE_H

#include "Member.h"
#include "ServiceResult.h"
#include <string>

class ScheduleService {
public:
    static std::string FormatDate(int d, int m, int y);
    static void StepDate(int& day, int& month, int& year, int offset);
    static bool HasClassOnDate(const GymList<GymClass>& schList, const std::string& dateStr);
    static GymList<int> GetClassesByDate(const GymList<GymClass>& schList, const std::string& dateStr);
    static ServiceResult SaveClass(GymList<GymClass>& schList, bool isEdit, int index,
                                   const std::string& dateStr, const std::string& timeStr,
                                   const std::string& className, const std::string& trainer,
                                   const std::string& room, const std::string& status,
                                   int& outDay, int& outMonth, int& outYear);
    static void DeleteClass(GymList<GymClass>& schList, int index);
};

#endif