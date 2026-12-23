#include "../BLL/ScheduleService.h"
#include "../algorithm/StringParsing.h"
#include "../BLL/PTService.h"
#include "../BLL/AccountManager.h"
#include "../BLL/ServiceResult.h"
#include <algorithm>
#include "Dashboard.h"
#include "../BLL/DashboardService.h"
#include "Theme.h"
#include <ctime>
#include <string>

void DrawDashboard(GymApp &app) {
    const GymList<Member> &memberList = app.getMembers();
    const GymList<GymClass> &classList = app.getClasses();
    const GymList<Equipment> &eqList = app.getEquipment();
    const GymList<PaymentRecord> &payList = app.getPayments();
    const GymList<PersonalTrainer> &ptsList = app.getTrainers();

    std::string todayStr = GetTodayDateString();
    static DashboardSummary sum;
    static GymList<int> todayClasses;
    static string lastKey;
    static int visitsToday=0, inside=0;
    string key = todayStr + to_string(DataRevision()) + (IsAdmin() ? "A" : "S");
    if (key != lastKey) {
        lastKey = key;
        visitsToday=0;
        inside=app.insideCount();
        for (const Visit &v:app.getVisits())
            if (v.arrival.substr(0,10)==todayStr) visitsToday++;
        sum = DashboardService::GetSummary(memberList, eqList, payList);
        todayClasses = DashboardService::GetTodayClasses(classList, todayStr, 3);
    }

    bool isAdmin = (IsAdmin());

    // 1. VẼ 3 THẺ TỔNG QUAN (Giữ nguyên bố cục, Staff chỉ che số bằng dấu *)
    DrawRectangleRounded({280, 120, 280, 130}, 0.1f, 10, bgCard);
    VeChu("TỔNG HỘI VIÊN", 300, 140, 18, textGray);
    VeChu(std::to_string(sum.totalMembers).c_str(), 300, 165, 48, textWhite);
    VeChu(TextFormat("Đang tập %d  |  Sắp hết %d",sum.active,sum.expiring), 300, 215, 14, neonGreen);

    DrawRectangleRounded({580, 120, 280, 130}, 0.1f, 10, bgCard);
    VeChu("TỔNG THIẾT BỊ", 600, 140, 18, textGray);
    VeChu(std::to_string(sum.totalEquipment).c_str(), 600, 165, 48, textWhite);
    VeChu(TextFormat("Hoạt động %d  |  Bảo trì %d",sum.activeEquipment,sum.maintenance), 600, 215, 14, neonOrange);

    DrawRectangleRounded({880, 120, 280, 130}, 0.1f, 10, bgCard);
    VeChu("TỔNG DOANH THU", 900, 140, 18, textGray);
    if (isAdmin) {
        VeChu(sum.shortRevenueText.c_str(), 900, 165, 48, textWhite);
        VeChu(TextFormat("Tháng %.1fM  |  Trước %.1fM",sum.monthRevenue/1e6,sum.previousRevenue/1e6), 900, 215, 14, neonGreen);
    } else {
        VeChu("****", 900, 172, 48, textGray);
        VeChu("Chỉ dành cho Quản trị viên", 900, 215, 14, textGray);
    }

    // 2. BIỂU ĐỒ
    DrawRectangleRounded({280, 280, 580, 320}, 0.05f, 10, bgCard);
    VeChu("ĐĂNG KÝ MỚI THEO THÁNG", 300, 300, 20, textWhite);
    DrawLine(320, 550, 820, 550, textGray);
    DrawLine(320, 350, 320, 550, textGray);
    Vector2 pts[6];
    // Nếu cả 6 tháng đều bằng 0, vẫn chia cho 1 khi vẽ biểu đồ.
    int peak = 1;
    for (int i = 0; i < 6; i++) {
        if (sum.monthly[i] > peak)
            peak = sum.monthly[i];
    }
    const float x[] = {320, 400, 500, 600, 700, 800};
    for (int i = 0; i < 6; ++i) {
        pts[i] = {x[i], 545.f - 165.f * sum.monthly[i] / peak};
        VeChu(sum.labels[i].c_str(),x[i]-14,562,14,textGray);
        VeChu(TextFormat("%d",sum.monthly[i]),x[i]-5,pts[i].y-24,16,textWhite);
        if (i) {
            DrawLineEx(pts[i - 1], pts[i], 4, neonGreen);
        }
        DrawCircleV(pts[i], 5, i == 5 ? neonOrange : textWhite);
    }
    // 3. DANH SÁCH LỚP HỌC HÔM NAY
    DrawRectangleRounded({880, 280, 280, 320}, 0.05f, 10, bgCard);
    VeChu("LỚP HỌC HÔM NAY", 900, 300, 20, textWhite);

    int classY = 345;
    for (int j = 0; j < todayClasses.size(); j++) {
        int i = todayClasses[j];
        DrawRectangleRounded({900, (float)classY, 240, 65}, 0.2f, 10, bgMain);
        string state = ScheduleService::StatusForDate(classList[i], todayStr);
        Color cColor = (state == "Đang diễn ra")
                           ? neonGreen
                           : ((state == "Đã hủy") ? neonRed : neonBlue);

        std::string pureTime = ExtractTimePartAlgo(classList[i].getTimeSlot());
        VeChu(pureTime.substr(0, 5).c_str(), 915, classY + 20, 20, cColor);
        VeChu(classList[i].getClassName().c_str(), 985, classY + 10, 18, textWhite);
        string coach = classList[i].getTrainerName();
        int idx = PTService::FindById(ptsList, coach);
        if (idx >= 0)
            coach = "HLV " + ptsList[idx].getName();
        VeChu(coach.c_str(), 985, classY + 35, 14, textGray);
        classY += 80;
    }
    if (todayClasses.empty())
        VeChu("Hôm nay chưa có lớp nào...", 910, 400, 16, textGray);

    DrawRectangleRounded({880,620,280,95},0.08f,10,bgCard);
    VeChu(TextFormat("Trong phòng %d  |  Lượt vào %d",inside,visitsToday),895,643,16,neonGreen);
    VeChu(TextFormat("Chờ thu %d  |  Hết hạn %d",sum.waiting,sum.expired),895,678,16,neonOrange);
    // 4. ĐỒNG HỒ HỆ THỐNG
    time_t now = time(0);
    tm *ltm = localtime(&now);
    const char *days[] = {"Chủ Nhật", "Thứ Hai", "Thứ Ba", "Thứ Tư", "Thứ Năm", "Thứ Sáu", "Thứ Bảy"};
    DrawRectangleRounded({280, 620, 580, 95}, 0.1f, 10, bgCard);
    VeChu("THỜI GIAN HỆ THỐNG", 300, 635, 16, textGray);
    VeChu(TextFormat("%02d:%02d:%02d", ltm->tm_hour, ltm->tm_min, ltm->tm_sec), 300, 655, 45, neonBlue);
    VeChu(TextFormat("%s, %s", days[ltm->tm_wday], todayStr.c_str()), 480, 670, 22, textWhite);
}
