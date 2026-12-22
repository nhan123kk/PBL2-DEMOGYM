#include "PaymentPage.h"
#include "PaymentService.h"
#include "Theme.h"
#include "raygui.h"
#include "Account.h"
#include <algorithm>
#include <string>
#include <cstring>

extern Account* currentUser;

static char searchBoxPay[64] = "";
static bool searchEditModePay = false;
static int selectedPayIndex = -1; 
static bool showPayModal = false, isEditPayMode = false;      
static bool showPayDetailModal = false; static int detailPayIndex = -1;
static bool showStatsModal = false;

static char inputPayId[64] = "", inputPayMember[64] = "", inputPayAmount[64] = "", inputPayDate[64] = "";
static bool editPayMember = false, editPayAmount = false, editPayDate = false;
static const char* statusOptions = "Da thanh toan;Chua thanh toan";
static int activeStatusIndex = 0; static bool editStatusDropdown = false; 
static float scrollOffsetPay = 0.0f; static std::string errorMsgPay = ""; static int errorTimerPay = 0;               

static void VeChu(const char* text, float x, float y, float size, Color color) { 
    DrawTextEx(modernFont, text, {x, y}, size, 1, color); 
}

void DrawPaymentPage(GymList<PaymentRecord>& payList, GymList<Member>& memberList) {
    VeChu("QUẢN LÝ THANH TOÁN", 280, 100, 32, textWhite);
    GuiSetStyle(TEXTBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
    GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
    
    bool blockUI = showPayModal || showPayDetailModal || showStatsModal;

    if (GuiTextBox({ 280, 150, 260, 40 }, searchBoxPay, 64, searchEditModePay)) searchEditModePay = !searchEditModePay;
    VeChu("Tìm mã GD, tên HV...", 290, 160, 16, searchBoxPay[0] == '\0' ? textGray : BLANK);

    if (currentUser != nullptr && currentUser->isAdmin()) {
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 14, 116, 144, 255 })); 
        if (GuiButton({ 560, 150, 140, 40 }, "THỐNG KÊ") && !blockUI) showStatsModal = true;
    }

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 20, 83, 45, 255 })); 
    if (GuiButton({ 720, 150, 120, 40 }, "THÊM MỚI") && !blockUI) { 
        showPayModal = true; isEditPayMode = false; errorMsgPay = ""; editStatusDropdown = false; 
        strncpy(inputPayId, PaymentService::GenerateNextId(payList).c_str(), 63);
        memset(inputPayMember, 0, 64); memset(inputPayAmount, 0, 64);
        strncpy(inputPayDate, GetTodayDateString().c_str(), 63); 
        activeStatusIndex = 0; 
    }

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 124, 45, 18, 255 })); 
    if (GuiButton({ 860, 150, 120, 40 }, "CHỈNH SỬA") && !blockUI && selectedPayIndex != -1 && selectedPayIndex < payList.size()) { 
        showPayModal = true; isEditPayMode = true; errorMsgPay = ""; editStatusDropdown = false;
        strncpy(inputPayId, payList[selectedPayIndex].getPaymentId().c_str(), 63);
        strncpy(inputPayMember, payList[selectedPayIndex].getMemberId().c_str(), 63);
        strncpy(inputPayAmount, std::to_string((long long)payList[selectedPayIndex].getAmount()).c_str(), 63);
        strncpy(inputPayDate, payList[selectedPayIndex].getDate().c_str(), 63);
        std::string currentStt = payList[selectedPayIndex].getStatus();
        activeStatusIndex = (currentStt == "Chua thanh toan" || currentStt == "Chưa thanh toán") ? 1 : 0; 
    }

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 127, 29, 29, 255 })); 
    if (GuiButton({ 1000, 150, 120, 40 }, "XÓA") && !blockUI && selectedPayIndex != -1 && selectedPayIndex < payList.size()) { 
        PaymentService::DeletePayment(payList, selectedPayIndex);
        selectedPayIndex = -1;
    }

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
    GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);

    DrawRectangleRounded({ 280, 210, 870, 550 }, 0.05f, 10, bgCard);
    VeChu("MÃ GD", 300, 225, 16, textGray); VeChu("HỘI VIÊN", 430, 225, 16, textGray);
    VeChu("SỐ TIỀN", 650, 225, 16, textGray); VeChu("NGÀY GD", 820, 225, 16, textGray);
    VeChu("TRẠNG THÁI", 970, 225, 16, textGray); DrawLine(280, 255, 1150, 255, {81, 99, 122, 255});

    GymList<int> filteredIndices = PaymentService::SearchPayments(payList, std::string(searchBoxPay));

    Rectangle listArea = { 280, 256, 870, 504 }; float itemHeight = 55.0f;
    if (!blockUI && CheckCollisionPointRec(GetMousePosition(), listArea)) scrollOffsetPay += GetMouseWheelMove() * 30.0f; 
    float maxScroll = std::min(0.0f, listArea.height - filteredIndices.size() * itemHeight);
    scrollOffsetPay = std::max(maxScroll, std::min(0.0f, scrollOffsetPay));

    BeginScissorMode(listArea.x, listArea.y, listArea.width, listArea.height);
    float startY = 275 + scrollOffsetPay;
    for (int i = 0; i < filteredIndices.size(); i++) {
        int actualIndex = filteredIndices[i];
        if (startY + 45 >= listArea.y && startY - 10 <= listArea.y + listArea.height) {
            Rectangle rowRect = { 280, startY - 10, 870, 45 };
            if (!blockUI && CheckCollisionPointRec(GetMousePosition(), rowRect) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) selectedPayIndex = actualIndex; 
            if (selectedPayIndex == actualIndex) { DrawRectangleRec(rowRect, bgCardHover); DrawRectangle(280, startY - 10, 4, 45, neonGreen); }

            VeChu(payList[actualIndex].getPaymentId().c_str(), 300, startY, 18, textWhite);
            VeChu(payList[actualIndex].getMemberId().c_str(), 430, startY, 18, textWhite);
            VeChu(FormatCurrencyAlgo(payList[actualIndex].getAmount()).c_str(), 650, startY, 18, neonOrange);
            VeChu(payList[actualIndex].getDate().c_str(), 820, startY, 18, textWhite);

            bool isPaid = (payList[actualIndex].getStatus() == "Da thanh toan" || payList[actualIndex].getStatus() == "Đã thanh toán");
            std::string stt = isPaid ? "Thành công" : "Chưa thanh toán";
            Color badgeBg = isPaid ? Color{ 20, 83, 45, 255 } : Color{ 185, 28, 28, 255 };
            Color badgeTextClr = isPaid ? neonGreen : Color{ 254, 202, 202, 255 };

            Rectangle statusRec = { 960, startY - 3, 140, 28 };
            DrawRectangleRounded(statusRec, 0.4f, 8, badgeBg);
            Vector2 textSize = MeasureTextEx(modernFont, stt.c_str(), 14, 1);
            VeChu(stt.c_str(), statusRec.x + (statusRec.width - textSize.x) / 2.0f, statusRec.y + (statusRec.height - textSize.y) / 2.0f, 14, badgeTextClr);

            Rectangle dotBtnRec = { 1120, startY - 3, 20, 28 };
            bool isDotHovered = !blockUI && CheckCollisionPointRec(GetMousePosition(), dotBtnRec);
            if (isDotHovered) {
                DrawRectangleRounded(dotBtnRec, 0.3f, 6, bgCardHover);
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { detailPayIndex = actualIndex; showPayDetailModal = true; }
            }
            float dotX = dotBtnRec.x + dotBtnRec.width / 2.0f;
            for (int d = 0; d < 3; d++) DrawCircle(dotX, dotBtnRec.y + 7 + d * 7, 2.5f, isDotHovered ? neonGreen : textGray);

            DrawLine(280, startY + 40, 1150, startY + 40, {51, 65, 85, 255});
        }
        startY += itemHeight;
    }
    EndScissorMode(); 

    // --- POPUP THỐNG KÊ DOANH THU ---
    if (showStatsModal) {
        DrawRectangle(0, 0, 1200, 800, { 0, 0, 0, 170 });
        Rectangle statsRec = { 350, 150, 500, 480 };
        DrawRectangleRounded(statsRec, 0.05f, 10, bgMain); DrawRectangleRoundedLines(statsRec, 0.05f, 10, neonOrange);
        VeChu("BÁO CÁO DOANH THU", statsRec.x + 130, statsRec.y + 25, 24, neonOrange);
        DrawLine(statsRec.x + 30, statsRec.y + 60, statsRec.x + statsRec.width - 30, statsRec.y + 60, { 51, 65, 85, 255 });

        RevenueStats stats = PaymentService::GetRevenueStats(payList);
        float sLblX = statsRec.x + 40, sValX = statsRec.x + 280, sY = statsRec.y + 90, sSpc = 55.0f;

        VeChu("Doanh thu Hôm nay:", sLblX, sY, 20, textGray); VeChu(FormatCurrencyAlgo(stats.revToday).c_str(), sValX, sY, 22, textWhite); sY += sSpc;
        VeChu("Doanh thu Tháng này:", sLblX, sY, 20, textGray); VeChu(FormatCurrencyAlgo(stats.revMonth).c_str(), sValX, sY, 22, textWhite); sY += sSpc;
        VeChu("Doanh thu Năm nay:", sLblX, sY, 20, textGray); VeChu(FormatCurrencyAlgo(stats.revYear).c_str(), sValX, sY, 22, textWhite); sY += sSpc;
        
        DrawLine(statsRec.x + 40, sY - 10, statsRec.x + statsRec.width - 40, sY - 10, { 51, 65, 85, 255 });
        VeChu("TỔNG DOANH THU:", sLblX, sY + 10, 22, neonGreen);
        VeChu(FormatCurrencyAlgo(stats.revTotal).c_str(), sValX - 20, sY + 10, 26, neonGreen);

        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER); GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 51, 65, 85, 255 }));
        if (GuiButton({ statsRec.x + 185, statsRec.y + 400, 130, 45 }, "ĐÓNG")) showStatsModal = false;
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
    }

    // --- POPUP CHI TIẾT HÓA ĐƠN ---
    if (showPayDetailModal && detailPayIndex >= 0 && detailPayIndex < payList.size()) {
        PaymentRecord& p = payList[detailPayIndex];
        std::string planName = PaymentService::GetMemberPlan(memberList, p.getMemberId());

        DrawRectangle(0, 0, 1200, 800, { 0, 0, 0, 170 });
        Rectangle popupRec = { 380, 150, 470, 460 };
        DrawRectangleRounded(popupRec, 0.05f, 10, bgMain); DrawRectangleRoundedLines(popupRec, 0.05f, 10, neonGreen);
        VeChu("CHI TIẾT HÓA ĐƠN", popupRec.x + 130, popupRec.y + 25, 22, neonGreen);
        DrawLine(popupRec.x + 30, popupRec.y + 60, popupRec.x + popupRec.width - 30, popupRec.y + 60, { 51, 65, 85, 255 });

        float lblX = popupRec.x + 40, valX = popupRec.x + 200, currY = popupRec.y + 80, lineSpacing = 45.0f;
        VeChu("Mã Giao Dịch:", lblX, currY, 18, textGray); VeChu(p.getPaymentId().c_str(), valX, currY, 18, textWhite); currY += lineSpacing;
        VeChu("Tên Hội Viên:", lblX, currY, 18, textGray); VeChu(p.getMemberId().c_str(), valX, currY, 18, textWhite); currY += lineSpacing;
        VeChu("Gói đăng ký:", lblX, currY, 18, textGray); VeChu(planName.c_str(), valX, currY, 18, neonBlue); currY += lineSpacing;
        VeChu("Số tiền:", lblX, currY, 18, textGray); VeChu(FormatCurrencyAlgo(p.getAmount()).c_str(), valX, currY, 20, neonOrange); currY += lineSpacing;
        VeChu("Ngày tạo GD:", lblX, currY, 18, textGray); VeChu(p.getDate().c_str(), valX, currY, 18, textWhite); currY += lineSpacing;

        VeChu("Trạng thái:", lblX, currY, 18, textGray);
        bool isPaid = (p.getStatus() == "Da thanh toan" || p.getStatus() == "Đã thanh toán");
        VeChu(isPaid ? "Đã thanh toán" : "Chưa thanh toán (Nợ)", valX, currY, 18, isPaid ? neonGreen : neonRed);
        
        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER); GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 51, 65, 85, 255 }));
        if (GuiButton({ popupRec.x + 170, popupRec.y + 390, 130, 42 }, "ĐÓNG")) showPayDetailModal = false;
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
    }

    // --- MODAL THÊM / SỬA HÓA ĐƠN ---
    if (showPayModal) {
        DrawRectangle(0, 0, 1200, 800, { 0, 0, 0, 150 }); 
        Rectangle modalRec = { 400, 120, 450, 560 };
        DrawRectangleRounded(modalRec, 0.05f, 10, bgMain); DrawRectangleRoundedLines(modalRec, 0.05f, 10, bgSidebar);
        VeChu(isEditPayMode ? "CHỈNH SỬA HÓA ĐƠN" : "TẠO HÓA ĐƠN MỚI", modalRec.x + 110, modalRec.y + 30, 24, neonGreen);

        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
        VeChu("Mã GD:", 450, 220, 18, textWhite); DrawRectangleRounded({550, 210, 250, 40}, 0.1f, 10, {51, 65, 85, 255}); VeChu(inputPayId, 560, 220, 18, textGray);
        VeChu("Hội viên:", 450, 280, 18, textWhite); if (GuiTextBox({ 550, 270, 250, 40 }, inputPayMember, 64, editPayMember)) editPayMember = !editPayMember;
        VeChu("Số tiền:", 450, 340, 18, textWhite); if (GuiTextBox({ 550, 330, 250, 40 }, inputPayAmount, 64, editPayAmount)) editPayAmount = !editPayAmount;
        FilterDigitsOnly(inputPayAmount, 12);
        VeChu("Ngày GD:", 450, 400, 18, textWhite); if (GuiTextBox({ 550, 390, 250, 40 }, inputPayDate, 64, editPayDate)) editPayDate = !editPayDate;

        if (errorTimerPay > 0) { VeChu(errorMsgPay.c_str(), 450, 505, 16, neonRed); errorTimerPay--; }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 20, 83, 45, 255 })); 
        if (GuiButton({ 480, 540, 130, 45 }, "LƯU LẠI") && !editStatusDropdown) {
            const char* sttArr[] = {"Da thanh toan", "Chua thanh toan"};
            ServiceResult res = PaymentService::SavePayment(payList, isEditPayMode, selectedPayIndex,
                inputPayId, inputPayMember, inputPayAmount, inputPayDate, sttArr[activeStatusIndex]);
            if (!res.success) { errorMsgPay = res.message; errorTimerPay = 180; }
            else showPayModal = false;
        }
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar)); 
        if (GuiButton({ 640, 540, 130, 45 }, "HỦY") && !editStatusDropdown) showPayModal = false;

        VeChu("Trạng thái:", 450, 460, 18, textWhite); GuiSetStyle(DROPDOWNBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
        if (GuiDropdownBox({ 550, 450, 250, 40 }, statusOptions, &activeStatusIndex, editStatusDropdown)) editStatusDropdown = !editStatusDropdown; 
    }
}