#include "MembersPage.h"
#include "MemberService.h"
#include "Theme.h"
#include "raygui.h"
#include <algorithm>
#include <string>
#include <cstring>

static char searchBox[64] = "";
static bool searchEditMode = false;
static int selectedMemberIndex = -1; 
static bool showModal = false, isEditMode = false;      
static bool showDetailModal = false; static int detailMemberIndex = -1;
static bool showRenewModal = false; static int renewPlanIndex = 0; static bool renewPlanDropdown = false;
static bool filterActive = true, filterAlmost = true, filterExpired = true;

static char inputId[64] = "", inputName[64] = "", inputPhone[64] = "";
static bool editName = false, editPhone = false;
static const char* planOptions = "Basic 1 Thang;Basic 3 Thang;VIP 6 Thang;VIP 12 Thang";
static int activePlanIndex = 0; static bool editPlanDropdown = false; 
static float scrollOffset = 0.0f; static std::string errorMessage = ""; static int errorTimer = 0;               

static Member lastDeletedMember; static int lastDeletedIndex = -1;        
static bool canUndo = false; static int undoTimer = 0;                

static void VeChu(const char* text, float x, float y, float size, Color color) { 
    DrawTextEx(modernFont, text, {x, y}, size, 1, color); 
}

void DrawMembersPage(GymList<Member>& memberList, GymList<PaymentRecord>& payList) {
    VeChu("QUẢN LÝ HỘI VIÊN", 280, 100, 32, textWhite);
    GuiSetStyle(TEXTBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
    GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);

    bool blockUI = showModal || showDetailModal || showRenewModal;
    const char* planArr[] = {"Basic 1 Thang", "Basic 3 Thang", "VIP 6 Thang", "VIP 12 Thang"};
    
    if (GuiTextBox({ 280, 150, 250, 40 }, searchBox, 64, searchEditMode)) searchEditMode = !searchEditMode;
    VeChu("Nhập tên / mã...", 290, 160, 16, searchBox[0] == '\0' ? textGray : BLANK);

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 180, 83, 9, 255 })); 
    if (GuiButton({ 560, 150, 120, 40 }, "GIA HẠN") && !blockUI && selectedMemberIndex != -1 && selectedMemberIndex < memberList.size()) {
        showRenewModal = true; renewPlanIndex = 0; renewPlanDropdown = false;
    }

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 20, 83, 45, 255 })); 
    if (GuiButton({ 695, 150, 130, 40 }, "THÊM MỚI") && !blockUI) { 
        showModal = true; isEditMode = false; errorMessage = ""; editPlanDropdown = false; 
        strncpy(inputId, MemberService::GenerateNextId(memberList).c_str(), 63);
        memset(inputName, 0, sizeof(inputName)); memset(inputPhone, 0, sizeof(inputPhone));
        activePlanIndex = 0; 
    }

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 124, 45, 18, 255 })); 
    if (GuiButton({ 840, 150, 130, 40 }, "CHỈNH SỬA") && !blockUI && selectedMemberIndex != -1 && selectedMemberIndex < memberList.size()) { 
        showModal = true; isEditMode = true; errorMessage = ""; editPlanDropdown = false;
        strncpy(inputId, memberList[selectedMemberIndex].getId().c_str(), 63);
        strncpy(inputName, memberList[selectedMemberIndex].getName().c_str(), 63);
        strncpy(inputPhone, memberList[selectedMemberIndex].getPhone().c_str(), 63);
        std::string currentPlan = memberList[selectedMemberIndex].getType();
        activePlanIndex = (currentPlan == "Basic 3 Thang") ? 1 : ((currentPlan == "VIP 6 Thang") ? 2 : ((currentPlan == "VIP 12 Thang") ? 3 : 0));
    }

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 127, 29, 29, 255 })); 
    if (GuiButton({ 985, 150, 120, 40 }, "XÓA") && !blockUI && selectedMemberIndex != -1 && selectedMemberIndex < memberList.size()) { 
        lastDeletedMember = memberList[selectedMemberIndex]; lastDeletedIndex = selectedMemberIndex;
        canUndo = true; undoTimer = 300; 
        MemberService::DeleteMember(memberList, payList, selectedMemberIndex);
        selectedMemberIndex = -1;
    }

    VeChu("Bộ lọc:", 280, 206, 18, textGray);
    GuiSetStyle(CHECKBOX, TEXT_ALIGNMENT, TEXT_ALIGN_RIGHT);
    GuiCheckBox({ 360, 205, 20, 20 }, " Đang tập (Xanh)", &filterActive);
    GuiCheckBox({ 540, 205, 20, 20 }, " Gần hết hạn (Đỏ)", &filterAlmost);
    GuiCheckBox({ 730, 205, 20, 20 }, " Hết hạn (Xám)", &filterExpired);

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
    GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);

    DrawRectangleRounded({ 280, 240, 870, 520 }, 0.05f, 10, bgCard);
    VeChu("MÃ HV", 300, 255, 16, textGray); VeChu("HỌ TÊN", 410, 255, 16, textGray);
    VeChu("SĐT", 620, 255, 16, textGray); VeChu("GÓI TẬP", 770, 255, 16, textGray);
    VeChu("CÒN LẠI", 910, 255, 16, textGray); VeChu("TRẠNG THÁI", 1020, 255, 16, textGray);
    DrawLine(280, 285, 1150, 285, {81, 99, 122, 255});

    GymList<int> filteredIndices = MemberService::SearchAndFilter(memberList, std::string(searchBox), filterActive, filterAlmost, filterExpired);

    Rectangle listArea = { 280, 286, 870, 474 }; 
    float itemHeight = 55.0f;
    if (!blockUI && CheckCollisionPointRec(GetMousePosition(), listArea)) scrollOffset += GetMouseWheelMove() * 30.0f; 
    float maxScroll = std::min(0.0f, listArea.height - filteredIndices.size() * itemHeight);
    scrollOffset = std::max(maxScroll, std::min(0.0f, scrollOffset));

    BeginScissorMode(listArea.x, listArea.y, listArea.width, listArea.height);
    float startY = 305 + scrollOffset;
    for (int i = 0; i < filteredIndices.size(); i++) {
        int actualIndex = filteredIndices[i];
        if (startY + 45 >= listArea.y && startY - 10 <= listArea.y + listArea.height) {
            Rectangle rowRect = { 280, startY - 10, 870, 45 };
            if (!blockUI && CheckCollisionPointRec(GetMousePosition(), rowRect) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) selectedMemberIndex = actualIndex; 
            if (selectedMemberIndex == actualIndex) { DrawRectangleRec(rowRect, bgCardHover); DrawRectangle(280, startY - 10, 4, 45, neonGreen); }

            VeChu(memberList[actualIndex].getId().c_str(), 300, startY, 18, textWhite);
            VeChu(memberList[actualIndex].getName().c_str(), 410, startY, 18, textWhite);
            VeChu(memberList[actualIndex].getPhone().c_str(), 620, startY, 18, textWhite);
            VeChu(memberList[actualIndex].getType().c_str(), 770, startY, 18, textWhite);

            int daysLeft = memberList[actualIndex].getRemainingDays();
            bool activeFlag = memberList[actualIndex].getIsActive();
            Color badgeBg, badgeTextClr, daysColor; const char* statusStr; std::string daysStr;

            if (activeFlag && daysLeft > 15) {
                badgeBg = { 20, 83, 45, 255 }; badgeTextClr = neonGreen; statusStr = "Active";
                daysStr = std::to_string(daysLeft) + " ngày"; daysColor = textWhite;
            } else if (activeFlag && daysLeft > 0) {
                badgeBg = { 185, 28, 28, 255 }; badgeTextClr = { 254, 202, 202, 255 }; statusStr = "Almost Expired";
                daysStr = std::to_string(daysLeft) + " ngày"; daysColor = neonRed;
            } else {
                badgeBg = { 71, 85, 105, 255 }; badgeTextClr = textWhite; statusStr = "Expired";
                daysStr = "Đã hết hạn"; daysColor = textGray;
            }

            VeChu(daysStr.c_str(), 910, startY, 18, daysColor);

            Rectangle statusRec = { 1010, startY - 3, 105, 28 };
            DrawRectangleRounded(statusRec, 0.4f, 8, badgeBg);
            Vector2 textSize = MeasureTextEx(modernFont, statusStr, 14, 1);
            VeChu(statusStr, statusRec.x + (statusRec.width - textSize.x) / 2.0f, statusRec.y + (statusRec.height - textSize.y) / 2.0f, 14, badgeTextClr);

            Rectangle dotBtnRec = { 1120, startY - 3, 20, 28 };
            bool isDotHovered = !blockUI && CheckCollisionPointRec(GetMousePosition(), dotBtnRec);
            if (isDotHovered) {
                DrawRectangleRounded(dotBtnRec, 0.3f, 6, bgCardHover);
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { detailMemberIndex = actualIndex; showDetailModal = true; }
            }
            float dotX = dotBtnRec.x + dotBtnRec.width / 2.0f;
            for (int d = 0; d < 3; d++) DrawCircle(dotX, dotBtnRec.y + 7 + d * 7, 2.5f, isDotHovered ? neonGreen : textGray);

            DrawLine(280, startY + 40, 1150, startY + 40, {51, 65, 85, 255});
        }
        startY += itemHeight;
    }
    EndScissorMode(); 

    if (canUndo && undoTimer > 0 && !blockUI) {
        undoTimer--;
        DrawRectangleRounded({ 700, 680, 430, 60 }, 0.2f, 10, { 15, 23, 42, 230 });
        DrawRectangleRoundedLines({ 700, 680, 430, 60 }, 0.2f, 10, neonOrange);
        VeChu(("Da xoa: " + lastDeletedMember.getName()).c_str(), 720, 700, 18, textWhite);
        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 20, 83, 45, 255 })); 
        if (GuiButton({ 990, 690, 120, 40 }, "HOAN TAC")) {
            MemberService::RestoreMember(memberList, lastDeletedIndex, lastDeletedMember);
            canUndo = false; undoTimer = 0; selectedMemberIndex = lastDeletedIndex;
        }
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar)); 
        if (undoTimer <= 0) canUndo = false; 
    }

    // --- POPUP GIA HẠN / HỦY GÓI ---
    if (showRenewModal && selectedMemberIndex >= 0 && selectedMemberIndex < memberList.size()) {
        Member& m = memberList[selectedMemberIndex];
        DrawRectangle(0, 0, 1200, 800, { 0, 0, 0, 170 });
        Rectangle renewRec = { 400, 180, 440, 360 };
        DrawRectangleRounded(renewRec, 0.05f, 10, bgMain); DrawRectangleRoundedLines(renewRec, 0.05f, 10, neonOrange);
        VeChu("GIA HẠN / ĐĂNG KÝ GÓI MỚI", renewRec.x + 65, renewRec.y + 25, 22, neonOrange);
        DrawLine(renewRec.x + 30, renewRec.y + 60, renewRec.x + renewRec.width - 30, renewRec.y + 60, { 51, 65, 85, 255 });

        float rLblX = renewRec.x + 35, rValX = renewRec.x + 160, rY = renewRec.y + 85, rSpacing = 38.0f;
        VeChu("Hội viên:", rLblX, rY, 18, textGray); VeChu(m.getName().c_str(), rValX, rY, 18, textWhite); rY += rSpacing;
        VeChu("Mã HV:", rLblX, rY, 18, textGray); VeChu(m.getId().c_str(), rValX, rY, 18, textWhite); rY += rSpacing;
        VeChu("Hạn cũ đến:", rLblX, rY, 18, textGray); VeChu(m.getEndDate().c_str(), rValX, rY, 18, textWhite); rY += rSpacing;

        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 20, 83, 45, 255 }));
        if (GuiButton({ renewRec.x + 30, renewRec.y + 285, 110, 42 }, "XÁC NHẬN") && !renewPlanDropdown) {
            MemberService::RenewPlan(memberList, payList, selectedMemberIndex, planArr[renewPlanIndex]);
            showRenewModal = false;
        }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 185, 28, 28, 255 }));
        if (GuiButton({ renewRec.x + 160, renewRec.y + 285, 110, 42 }, "XÓA GÓI") && !renewPlanDropdown) {
            MemberService::CancelPlan(memberList, payList, selectedMemberIndex);
            showRenewModal = false;
        }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
        if (GuiButton({ renewRec.x + 290, renewRec.y + 285, 110, 42 }, "HỦY") && !renewPlanDropdown) showRenewModal = false;

        VeChu("Chọn gói mới:", rLblX, rY, 18, textGray);
        GuiSetStyle(DROPDOWNBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
        if (GuiDropdownBox({ rValX, rY - 3, 240, 38 }, planOptions, &renewPlanIndex, renewPlanDropdown)) renewPlanDropdown = !renewPlanDropdown;
    }

    // --- POPUP CHI TIẾT (Đa hình động Person* -> Member) ---
    if (showDetailModal && detailMemberIndex >= 0 && detailMemberIndex < memberList.size()) {
        Member& m = memberList[detailMemberIndex];
        Person* personPtr = &m;

        DrawRectangle(0, 0, 1200, 800, { 0, 0, 0, 170 });
        Rectangle popupRec = { 380, 160, 470, 480 };
        DrawRectangleRounded(popupRec, 0.05f, 10, bgMain); DrawRectangleRoundedLines(popupRec, 0.05f, 10, neonGreen);
        VeChu("THÔNG TIN CHI TIẾT HỘI VIÊN", popupRec.x + 50, popupRec.y + 25, 22, neonGreen);
        DrawLine(popupRec.x + 30, popupRec.y + 60, popupRec.x + popupRec.width - 30, popupRec.y + 60, { 51, 65, 85, 255 });

        float lblX = popupRec.x + 40, valX = popupRec.x + 200, currY = popupRec.y + 80, lineSpacing = 38.0f;
        VeChu("Mã Hội Viên:", lblX, currY, 18, textGray); VeChu(personPtr->getId().c_str(), valX, currY, 18, textWhite); currY += lineSpacing;
        VeChu("Họ và Tên:", lblX, currY, 18, textGray); VeChu(personPtr->getName().c_str(), valX, currY, 18, textWhite); currY += lineSpacing;
        VeChu("Số điện thoại:", lblX, currY, 18, textGray); VeChu(personPtr->getPhone().c_str(), valX, currY, 18, textWhite); currY += lineSpacing;
        VeChu("Phân loại (OOP):", lblX, currY, 18, textGray); VeChu(personPtr->getRoleDescription().c_str(), valX, currY, 18, neonBlue); currY += lineSpacing;
        VeChu("Ngày bắt đầu:", lblX, currY, 18, textGray); VeChu(m.getStartDate().c_str(), valX, currY, 18, textWhite); currY += lineSpacing;
        VeChu("Ngày kết thúc:", lblX, currY, 18, textGray); VeChu(m.getEndDate().c_str(), valX, currY, 18, textWhite); currY += lineSpacing;

        int daysLeft = m.getRemainingDays();
        Color daysColor = (daysLeft > 15) ? neonGreen : ((daysLeft > 0) ? neonRed : textGray);
        VeChu("Thời gian còn lại:", lblX, currY, 18, textGray);
        std::string daysText = (daysLeft > 0) ? (std::to_string(daysLeft) + " ngày") : ("Hết hạn (" + std::to_string(daysLeft) + " ngày)");
        VeChu(daysText.c_str(), valX, currY, 18, daysColor); currY += lineSpacing;

        VeChu("Trạng thái:", lblX, currY, 18, textGray);
        const char* stStr = (m.getIsActive() && daysLeft > 15) ? "Active (Đang tập)" : 
                           ((m.getIsActive() && daysLeft > 0) ? "Almost Expired (Gần hết)" : "Expired (Hết hạn)");
        VeChu(stStr, valX, currY, 18, daysColor);

        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 51, 65, 85, 255 }));
        if (GuiButton({ popupRec.x + 170, popupRec.y + 415, 130, 42 }, "ĐÓNG")) showDetailModal = false;
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
    }

    // --- MODAL THÊM / SỬA HỘI VIÊN ---
    if (showModal) {
        DrawRectangle(0, 0, 1200, 800, { 0, 0, 0, 150 }); 
        DrawRectangleRounded({ 400, 150, 450, 500 }, 0.05f, 10, bgMain); DrawRectangleRoundedLines({ 400, 150, 450, 500 }, 0.05f, 10, bgSidebar);
        VeChu(isEditMode ? "CHỈNH SỬA HỘI VIÊN" : "THÊM HỘI VIÊN MỚI", 520, 180, 24, neonGreen);

        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
        VeChu("Mã HV:", 450, 260, 20, textWhite); DrawRectangleRounded({550, 250, 250, 40}, 0.1f, 10, {51, 65, 85, 255}); VeChu(inputId, 560, 260, 20, textGray);
        VeChu("Họ Tên:", 450, 320, 20, textWhite); if (GuiTextBox({ 550, 310, 250, 40 }, inputName, 64, editName)) { editName = !editName; editPhone = false; }
        VeChu("SĐT:", 450, 380, 20, textWhite); if (GuiTextBox({ 550, 370, 250, 40 }, inputPhone, 64, editPhone)) { editPhone = !editPhone; editName = false; }
        FilterDigitsOnly(inputPhone, 10);

        if (errorTimer > 0) { VeChu(errorMessage.c_str(), 435, 485, 16, neonRed); errorTimer--; }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 20, 83, 45, 255 })); 
        if (GuiButton({ 480, 520, 130, 45 }, "LƯU LẠI") && !editPlanDropdown) {
            ServiceResult res = isEditMode
                ? MemberService::EditMember(memberList, payList, selectedMemberIndex, inputId, inputName, inputPhone, planArr[activePlanIndex])
                : MemberService::AddMember(memberList, payList, inputId, inputName, inputPhone, planArr[activePlanIndex]);
            if (!res.success) { errorMessage = res.message; errorTimer = 180; }
            else showModal = false;
        }
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar)); 
        if (GuiButton({ 640, 520, 130, 45 }, "HỦY") && !editPlanDropdown) showModal = false;

        VeChu("Gói Tập:", 450, 440, 20, textWhite); GuiSetStyle(DROPDOWNBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
        if (GuiDropdownBox({ 550, 430, 250, 40 }, planOptions, &activePlanIndex, editPlanDropdown)) editPlanDropdown = !editPlanDropdown; 
    }
}