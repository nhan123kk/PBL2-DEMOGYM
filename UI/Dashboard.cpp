#include "Dashboard.h"
#include "DashboardService.h"
#include "Theme.h"
#include <ctime>
#include <string>

static void VeChu(const char* text, float x, float y, float size, Color color) {
    DrawTextEx(modernFont, text, {x, y}, size, 1, color);
}

void DrawDashboard(GymList<Member>& memberList, 
                   GymList<GymClass>& classList, 
                   GymList<Equipment>& eqList, 
                   GymList<PaymentRecord>& payList) {
    
    std::string todayStr = GetTodayDateString();
    DashboardSummary sum = DashboardService::GetSummary(memberList, eqList, payList);
    GymList<int> todayClasses = DashboardService::GetTodayClasses(classList, todayStr, 3);

    // 1. VẼ 3 THẺ TỔNG QUAN
    DrawRectangleRounded({ 280, 120, 280, 130 }, 0.1f, 10, bgCard);
    VeChu("TỔNG HỘI VIÊN", 300, 140, 18, textGray);
    VeChu(std::to_string(sum.totalMembers).c_str(), 300, 165, 48, textWhite); 
    VeChu("Đã đồng bộ thời gian thực", 300, 215, 14, neonGreen);

    DrawRectangleRounded({ 580, 120, 280, 130 }, 0.1f, 10, bgCard);
    VeChu("TỔNG THIẾT BỊ", 600, 140, 18, textGray);
    VeChu(std::to_string(sum.totalEquipment).c_str(), 600, 165, 48, textWhite);
    VeChu(("Đang hoạt động: " + std::to_string(sum.activeEquipment)).c_str(), 600, 215, 14, neonOrange);

    DrawRectangleRounded({ 880, 120, 280, 130 }, 0.1f, 10, bgCard);
    VeChu("TỔNG DOANH THU", 900, 140, 18, textGray);
    VeChu(sum.shortRevenueText.c_str(), 900, 165, 48, textWhite);
    VeChu("Đã tổng hợp toàn hệ thống", 900, 215, 14, neonGreen);

    // 2. BIỂU ĐỒ
    DrawRectangleRounded({ 280, 280, 580, 320 }, 0.05f, 10, bgCard);
    VeChu("TĂNG TRƯỞNG HỘI VIÊN", 300, 300, 20, textWhite);
    DrawLine(320, 550, 820, 550, textGray); DrawLine(320, 350, 320, 550, textGray); 
    Vector2 pts[] = {{320, 520}, {400, 480}, {500, 500}, {600, 420}, {700, 380}, {800, 400}};
    for (int i = 0; i < 5; i++) {
        DrawLineEx(pts[i], pts[i+1], 4, neonGreen);
        DrawCircleV(pts[i+1], 5, (i == 4) ? neonOrange : textWhite);
    }

    // 3. DANH SÁCH LỚP HỌC HÔM NAY
    DrawRectangleRounded({ 880, 280, 280, 320 }, 0.05f, 10, bgCard);
    VeChu("LỚP HỌC HÔM NAY", 900, 300, 20, textWhite);
    
    int classY = 345;
    for (int j = 0; j < todayClasses.size(); j++) {
        int i = todayClasses[j];
        DrawRectangleRounded({ 900, (float)classY, 240, 65 }, 0.2f, 10, bgMain);
        Color cColor = (classList[i].getStatus() == "Đang diễn ra") ? neonGreen :
                       ((classList[i].getStatus() == "Đã hủy") ? neonRed : neonBlue);

        std::string pureTime = ExtractTimePartAlgo(classList[i].getTimeSlot());
        VeChu(pureTime.substr(0, 5).c_str(), 915, classY + 20, 20, cColor);
        VeChu(classList[i].getClassName().c_str(), 985, classY + 10, 18, textWhite);
        VeChu(classList[i].getTrainerName().c_str(), 985, classY + 35, 14, textGray);
        classY += 80;
    }
    if (todayClasses.empty()) VeChu("Hôm nay chưa có lớp nào...", 910, 400, 16, textGray);

    // 4. ĐỒNG HỒ HỆ THỐNG
    time_t now = time(0); tm *ltm = localtime(&now);
    const char* days[] = {"Chủ Nhật", "Thứ Hai", "Thứ Ba", "Thứ Tư", "Thứ Năm", "Thứ Sáu", "Thứ Bảy"};
    DrawRectangleRounded({ 280, 620, 580, 95 }, 0.1f, 10, bgCard);
    VeChu("THỜI GIAN HỆ THỐNG", 300, 635, 16, textGray);
    VeChu(TextFormat("%02d:%02d:%02d", ltm->tm_hour, ltm->tm_min, ltm->tm_sec), 300, 655, 45, neonBlue); 
    VeChu(TextFormat("%s, %s", days[ltm->tm_wday], todayStr.c_str()), 480, 670, 22, textWhite);
}