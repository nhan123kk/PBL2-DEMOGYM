#include "../algorithm/StringParsing.h"
#include <algorithm>
#include "../DAL/FileLoader.h"
#include "AccountManager.h"
#include "../algorithm/Validation.h"
#include "ScheduleService.h"
#include <cstdio>

std::string ScheduleService::FormatDate(int d, int m, int y) {
    char buf[16];
    snprintf(buf, sizeof(buf), "%02d/%02d/%04d", d, m, y);
    return std::string(buf);
}

void ScheduleService::StepDate(int &day, int &month, int &year, int offset) {
    if ((year <= 1900 && month == 1 && day == 1 && offset < 0) ||
        (year >= 9999 && month == 12 && day == 31 && offset > 0))
        return;
    day += offset;
    while (day > GetDaysInMonthAlgo(month, year)) {
        day -= GetDaysInMonthAlgo(month, year);
        if (++month > 12) {
            month = 1;
            year++;
        }
    }
    while (day < 1) {
        if (--month < 1) {
            month = 12;
            year--;
        }
        day += GetDaysInMonthAlgo(month, year);
    }
}

// V2 từng gán ngày chạy đầu tiên cho bộ lịch mẫu chưa ghi ngày.
// Chỉ nhận diện khi đủ đúng 7 lớp gốc cùng ngày, không đổi lịch tùy chỉnh.
void ScheduleService::RecognizeOldSample(GymList<GymClass> &classes) {
    if (classes.size() != 7) return;
    string date = ExtractDatePartAlgo(classes[0].getTimeSlot());
    if (date == TemplateDate) return;
    const string sample[] = {
        "06:00 - 07:30|Yoga|HLV Nguyen Mai",
        "08:00 - 09:30|HIIT Đốt Mỡ|HLV Tuan Anh",
        "15:00 - 16:30|Zumba Dance|HLV Minh Anh",
        "17:30 - 19:00|Kickboxing Cơ Bản|HLV Tien Dung",
        "17:30 - 19:00|Yoga Trị Liệu|HLV Le Thuy",
        "19:30 - 21:00|Nâng Tạ Nặng|HLV Quoc Bao",
        "19:30 - 21:00|Cardio Sức Bền|HLV Hoang Hai"
    };
    for (int i = 0; i < classes.size(); ++i) {
        const GymClass &c = classes[i];
        if (ExtractDatePartAlgo(c.getTimeSlot()) != date ||
            ExtractTimePartAlgo(c.getTimeSlot()) + "|" + c.getClassName() + "|" + c.getTrainerName() != sample[i])
            return;
    }
    for (GymClass &c : classes)
        c = GymClass(string(TemplateDate) + "#" + ExtractTimePartAlgo(c.getTimeSlot()),
                     c.getClassName(), c.getTrainerName(), c.getRoom(), c.getStatus());
}

bool ScheduleService::IsWeekday(const string &date) {
    int d, m, y;
    return InputRules::date(date, d, m, y) && GetDayOfWeekAlgo(d, m, y) < 5;
}

string ScheduleService::StatusForDate(const GymClass &lesson, const string &date) {
    if (lesson.getStatus() == "Đã hủy" || ExtractDatePartAlgo(lesson.getTimeSlot()) != TemplateDate)
        return lesson.getStatus();
    int today = DateKey(GetTodayDateString());
    if (DateKey(date) < today) return "Đã kết thúc";
    if (DateKey(date) > today) return "Sắp diễn ra";
    time_t now = time(nullptr);
    tm *clock = localtime(&now);
    if (!clock) return lesson.getStatus();
    int minutes = clock->tm_hour * 60 + clock->tm_min;
    string slot = ExtractTimePartAlgo(lesson.getTimeSlot());
    if (minutes < InputRules::minutes(slot.substr(0, 5))) return "Sắp diễn ra";
    if (minutes < InputRules::minutes(slot.substr(8))) return "Đang diễn ra";
    return "Đã kết thúc";
}

static bool visibleOn(const GymClass &lesson, const string &date) {
    string source = ExtractDatePartAlgo(lesson.getTimeSlot());
    return source == ScheduleService::TemplateDate || source == date;
}

bool ScheduleService::HasClassOnDate(const GymList<GymClass> &schList, const std::string &dateStr) {
    if (!IsWeekday(dateStr)) return false;
    for (int i = 0; i < schList.size(); i++) {
        if (visibleOn(schList[i], dateStr))
            return true;
    }
    return false;
}

GymList<int> ScheduleService::GetClassesByDate(const GymList<GymClass> &schList,
                                               const std::string &dateStr) {
    GymList<int> indices;
    if (!IsWeekday(dateStr)) return indices;
    for (int i = 0; i < schList.size(); i++) {
        if (visibleOn(schList[i], dateStr))
            indices.push_back(i);
    }
    // Sắp xếp chèn theo giờ. Chỉ đổi thứ tự các chỉ số trong ngày đang xem.
    for (int i = 1; i < indices.size(); i++) {
        int current = indices[i];
        string time = ExtractTimePartAlgo(schList[current].getTimeSlot());
        int j = i - 1;
        while (j >= 0 && ExtractTimePartAlgo(schList[indices[j]].getTimeSlot()) > time) {
            indices[j + 1] = indices[j];
            j--;
        }
        indices[j + 1] = current;
    }
    return indices;
}

// Chuyên môn được nhận diện từ tên lớp, phòng chỉ là gợi ý khi tên chung.
bool ScheduleService::CanTeach(const PersonalTrainer &pt, string name, const string &room, const string &time) {
    if (pt.getStatus()!="Hoạt động") return false;
    int begin=InputRules::minutes(time.substr(0,5)), end=InputRules::minutes(time.substr(8));
    string shift=pt.getShift();
    if (shift=="Ca Sáng (06h-12h)") {
        if (begin<360 || end>720) return false;
    } else if (shift=="Ca Chiều (12h-18h)") {
        if (begin<720 || end>1080) return false;
    } else if (shift=="Ca Tối (18h-22h)") {
        if (begin<1080 || end>1320) return false;
    } else if (shift!="Linh hoạt") return false;
    for (char &ch:name) if (ch>='A' && ch<='Z') ch+=32;
    string required;
    if (name.find("kickboxing")!=string::npos || name.find("kick boxing")!=string::npos)
        required="Kickboxing";
    else if (name.find("boxing")!=string::npos) required="Boxing";
    else if (name.find("yoga")!=string::npos) required="Yoga";
    else if (name.find("pilates")!=string::npos) required="Pilates";
    else if (name.find("gym")!=string::npos || name.find("hiit")!=string::npos ||
             name.find("cardio")!=string::npos || name.find("tạ")!=string::npos ||
             name.find("zumba")!=string::npos) required="Thể hình (Gym)";
    else if (room=="Phòng Yoga") required="Yoga";
    else if (room=="Khu Kickboxing") required="Kickboxing";
    else required="Thể hình (Gym)";
    return pt.getSpecialty()==required;
}

ServiceResult ScheduleService::SaveClass(const GymList<PersonalTrainer> &pts, GymList<GymClass> &schList,
                                         bool isEdit, int index, const std::string &dateStr,
                                         const std::string &timeStr, const std::string &className,
                                         const std::string &input, const std::string &room,
                                         const std::string &status, int &outDay, int &outMonth,
                                         int &outYear) {
    int d = 0, m = 0, y = 0;
    if (dateStr.empty() || timeStr.empty() || className.empty())
        return {false, "Vui lòng nhập đủ thông tin!"};
    if (!InputRules::date(dateStr, d, m, y))
        return {false, "Ngày không hợp lệ. Dùng DD/MM/YYYY."};
    if (!IsWeekday(dateStr)) return {false, "Thứ Bảy và Chủ nhật nghỉ học."};
    if (!InputRules::slot(timeStr))
        return {false, "Dùng HH:MM - HH:MM, từ 05:00 và giờ cuối sau giờ đầu."};

    RequireAccess();
    string trainer = input;
    if (Store::findId(pts, input) < 0) {
        int found = -1;
        for (int i = 0; i < pts.size(); ++i)
            if (input == pts[i].getName() || input == "HLV " + pts[i].getName()) {
                if (found >= 0)
                    return {false, "Trùng tên, vui lòng nhập mã PT."};
                found = i;
            }
        if (found >= 0)
            trainer = pts[found].getId();
    }
    bool existing =
        isEdit && Store::validIndex(schList, index) && schList[index].getTrainerName() == trainer;
    if (!InputRules::text(className) || !InputRules::room(room) || !InputRules::status(status) ||
        (!existing && Store::findId(pts, trainer) < 0))
        return {false, "Kiểm tra lớp, phòng và mã PT."};
    if (isEdit && !Store::validIndex(schList, index))
        return {false, "Lớp không tồn tại."};
    int coach = Store::findId(pts,trainer);
    if (status!="Đã hủy" && (coach<0 || !CanTeach(pts[coach],className,room,timeStr)))
        return {false,"Kiểm tra PT, ca và chuyên môn."};
    for (int i = 0; i < schList.size(); ++i) {
        const GymClass &c = schList[i];
        if ((isEdit && i == index) || c.getStatus() == "Đã hủy" || status == "Đã hủy")
            continue;
        // Lớp mẫu chiếm khung giờ này trên mọi ngày làm việc.
        if (dateStr == TemplateDate ? !IsWeekday(ExtractDatePartAlgo(c.getTimeSlot()))
                                    : !visibleOn(c, dateStr))
            continue;
        string old = ExtractTimePartAlgo(c.getTimeSlot());
        if (timeStr.substr(0, 5) < old.substr(8) && old.substr(0, 5) < timeStr.substr(8)) {
            if (c.getRoom() == room)
                return {false, "Phòng trùng giờ."};
            if (c.getTrainerName() == trainer || c.getTrainerName()==pts[coach].getName() ||
                c.getTrainerName()=="HLV "+pts[coach].getName())
                return {false, "PT trùng giờ."};
        }
    }
    std::string combined = FormatDate(d, m, y) + "#" + timeStr;
    GymClass newCls(combined, className, trainer, room, status);

    GymList<GymClass> next = schList;
    if (isEdit)
        next[index] = newCls;
    else
        next.push_back(newCls);
    Store::install("schedule", schList, next);
    outDay = d;
    outMonth = m;
    outYear = y;
    return {true, "Đã lưu."};
}
void ScheduleService::DeleteClass(GymList<GymClass> &schList, int index) {
    RequireAccess();
    if (!Store::validIndex(schList, index))
        return;
    GymList<GymClass> next = schList;
    next.erase(index);
    Store::install("schedule", schList, next);
}
