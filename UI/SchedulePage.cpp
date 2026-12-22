#include "SchedulePage.h"
#include "ScheduleService.h"
#include "Theme.h"
#include "raygui.h"
#include <algorithm>
#include <cstring>
#include <string>

static bool isDateInitialized = false;
static int selDay = 8, selMonth = 11, selYear = 2026;
static int viewMonth = 11, viewYear = 2026;
static bool showCalendarPopup = false;

static void SetTodayDate() {
    sscanf(GetTodayDateString().c_str(), "%d/%d/%d", &selDay, &selMonth, &selYear);
    viewMonth = selMonth; viewYear = selYear;
}

static bool showSchModal = false, isEditMode = false; static int selectedSchIndex = -1;
static char inputSchDate[32] = "", inputSchTime[64] = "", inputSchClass[64] = "", inputSchTrainer[64] = "";
static bool editSchDate = false, editSchTime = false, editSchClass = false, editSchTrainer = false;
static const char* roomOptions = "Phòng Yoga;Phòng Group X;Khu Kickboxing;Khu Cardio;Khu Tạ Tự Do";
static int activeRoomIndex = 0; static bool editRoomDropdown = false;
static const char* statusOptions = "Sắp diễn ra;Đang diễn ra;Đã kết thúc;Đã hủy";
static int activeStatusIndex = 0; static bool editStatusDropdown = false;
static float scrollOffset = 0.0f; static std::string errorMessage = ""; static int errorTimer = 0;

static void VeChu(const char* text, float x, float y, float size, Color color) {
    DrawTextEx(modernFont, text, {x, y}, size, 1, color);
}

void DrawSchedulePage(GymList<GymClass>& schList, GymList<PersonalTrainer>& ptList) {
    if (!isDateInitialized) { SetTodayDate(); isDateInitialized = true; }

    bool blockUI = showSchModal || showCalendarPopup;
    std::string curDateStr = ScheduleService::FormatDate(selDay, selMonth, selYear);
    const char* roomArr[] = {"Phòng Yoga", "Phòng Group X", "Khu Kickboxing", "Khu Cardio", "Khu Tạ Tự Do"};
    const char* stArr[] = {"Sắp diễn ra", "Đang diễn ra", "Đã kết thúc", "Đã hủy"};

    GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
    GuiSetStyle(TEXTBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);

    // 1. THANH CHỌN NGÀY
    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
    if (GuiButton({ 280, 80, 40, 40 }, "<") && !blockUI) {
        ScheduleService::StepDate(selDay, selMonth, selYear, -1);
        viewMonth = selMonth; viewYear = selYear; selectedSchIndex = -1;
    }

    const char* thuArr[7] = { "Thứ 2", "Thứ 3", "Thứ 4", "Thứ 5", "Thứ 6", "Thứ 7", "CN" };
    int dow = GetDayOfWeekAlgo(selDay, selMonth, selYear);
    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 30, 58, 138, 255 }));
    if (GuiButton({ 326, 80, 215, 40 }, TextFormat("%s - %02d/%02d/%04d", thuArr[dow], selDay, selMonth, selYear)) && !showSchModal) {
        showCalendarPopup = !showCalendarPopup; viewMonth = selMonth; viewYear = selYear;
    }

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
    if (GuiButton({ 547, 80, 40, 40 }, ">") && !blockUI) {
        ScheduleService::StepDate(selDay, selMonth, selYear, 1);
        viewMonth = selMonth; viewYear = selYear; selectedSchIndex = -1;
    }

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 15, 118, 110, 255 }));
    if (GuiButton({ 595, 80, 125, 40 }, "HÔM NAY") && !blockUI) { SetTodayDate(); selectedSchIndex = -1; }

    // 2. CÁC NÚT THÊM / SỬA / XÓA
    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 20, 83, 45, 255 })); 
    if (GuiButton({ 740, 80, 130, 40 }, "THÊM LỊCH") && !blockUI) { 
        showSchModal = true; isEditMode = false; errorMessage = "";
        strncpy(inputSchDate, curDateStr.c_str(), 31);
        memset(inputSchTime, 0, 64); memset(inputSchClass, 0, 64); memset(inputSchTrainer, 0, 64);
        if (!ptList.empty()) strncpy(inputSchTrainer, ("HLV " + ptList[0].getName()).c_str(), 63);
        activeRoomIndex = activeStatusIndex = 0;
    }

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 124, 45, 18, 255 })); 
    if (GuiButton({ 880, 80, 130, 40 }, "CHỈNH SỬA") && !blockUI && selectedSchIndex != -1 && selectedSchIndex < schList.size()) { 
        showSchModal = true; isEditMode = true; errorMessage = "";
        strncpy(inputSchDate, ExtractDatePartAlgo(schList[selectedSchIndex].getTimeSlot()).c_str(), 31);
        strncpy(inputSchTime, ExtractTimePartAlgo(schList[selectedSchIndex].getTimeSlot()).c_str(), 63);
        strncpy(inputSchClass, schList[selectedSchIndex].getClassName().c_str(), 63);
        strncpy(inputSchTrainer, schList[selectedSchIndex].getTrainerName().c_str(), 63);
        activeRoomIndex = 0; for (int i = 0; i < 5; i++) if (schList[selectedSchIndex].getRoom() == roomArr[i]) activeRoomIndex = i;
        activeStatusIndex = 0; for (int i = 0; i < 4; i++) if (schList[selectedSchIndex].getStatus() == stArr[i]) activeStatusIndex = i;
    }

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 127, 29, 29, 255 })); 
    if (GuiButton({ 1020, 80, 130, 40 }, "XÓA LỚP") && !blockUI && selectedSchIndex != -1 && selectedSchIndex < schList.size()) { 
        ScheduleService::DeleteClass(schList, selectedSchIndex);
        selectedSchIndex = -1;
    }
    
    // 3. VẼ LƯỚI THỜI KHÓA BIỂU
    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
    DrawRectangleRounded({ 280, 135, 870, 635 }, 0.05f, 10, bgCard);
    float colWidth = (870.0f - 70.0f) / 5.0f, startX = 350.0f;
    for (int i = 0; i < 5; i++) {
        VeChu(roomArr[i], startX + (i * colWidth) + 20, 150, 18, neonBlue);
        if (i > 0) DrawLine(startX + (i * colWidth), 135, startX + (i * colWidth), 770, {51, 65, 85, 255}); 
    }
    DrawLine(280, 180, 1150, 180, {81, 99, 122, 255}); 

    Rectangle gridArea = { 280, 181, 870, 589 }; float hourHeight = 65.0f; int startHour = 6, endHour = 21;   
    if (!blockUI && CheckCollisionPointRec(GetMousePosition(), gridArea)) scrollOffset += GetMouseWheelMove() * 40.0f; 
    float maxScroll = std::min(0.0f, gridArea.height - (endHour - startHour + 1) * hourHeight);
    scrollOffset = std::max(maxScroll, std::min(0.0f, scrollOffset));

    GymList<int> dayClasses = ScheduleService::GetClassesByDate(schList, curDateStr);

    BeginScissorMode(gridArea.x, gridArea.y, gridArea.width, gridArea.height);
    for (int h = startHour; h <= endHour; h++) {
        float yPos = 195 + (h - startHour) * hourHeight + scrollOffset;
        if (yPos > 135 && yPos < 800) { VeChu(TextFormat("%02d:00", h), 290, yPos - 10, 16, textGray); DrawLine(350, yPos, 1150, yPos, {51, 65, 85, 150}); }
    }

    for (int j = 0; j < dayClasses.size(); j++) {
        int i = dayClasses[j];
        std::string pureTime = ExtractTimePartAlgo(schList[i].getTimeSlot());
        int colIdx = 4; for (int c = 0; c < 5; c++) if (schList[i].getRoom() == roomArr[c]) { colIdx = c; break; }
        float sTime = ParseTimeSlotAlgo(pureTime, false), eTime = ParseTimeSlotAlgo(pureTime, true);
        float evY = 195 + (sTime - startHour) * hourHeight + scrollOffset, evHeight = (eTime - sTime) * hourHeight;
        
        if (evY + evHeight < gridArea.y || evY > gridArea.y + gridArea.height) continue;
        Rectangle evRect = { startX + (colIdx * colWidth) + 3, evY, colWidth - 6, evHeight - 2 };
        if (!blockUI && CheckCollisionPointRec(GetMousePosition(), evRect) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) selectedSchIndex = i;

        Color baseColor = (schList[i].getStatus() == "Đang diễn ra") ? Color{34, 197, 94, 255} :
                          ((schList[i].getStatus() == "Đã kết thúc") ? Color{107, 114, 128, 255} :
                          ((schList[i].getStatus() == "Đã hủy") ? Color{239, 68, 68, 255} : Color{59, 130, 246, 255}));

        DrawRectangleRounded(evRect, 0.15f, 5, ColorAlpha(baseColor, selectedSchIndex == i ? 0.6f : 0.2f));
        DrawRectangle(evRect.x, evRect.y, 4, evRect.height, baseColor); 
        if (selectedSchIndex == i) DrawRectangleRoundedLines(evRect, 0.15f, 5, textWhite); 

        VeChu(schList[i].getClassName().c_str(), evRect.x + 8, evRect.y + 5, 15, textWhite);
        if (evHeight >= 40) VeChu(pureTime.c_str(), evRect.x + 8, evRect.y + 24, 13, textGray);
        if (evHeight >= 60) VeChu(schList[i].getTrainerName().c_str(), evRect.x + 8, evRect.y + 40, 13, baseColor);
    }
    EndScissorMode();

    // 4. POPUP LỊCH CHỌN NGÀY
    if (showCalendarPopup) {
        Rectangle calPopup = { 280, 125, 340, 355 };
        DrawRectangleRounded(calPopup, 0.05f, 10, bgMain); DrawRectangleRoundedLines(calPopup, 0.05f, 10, neonBlue);
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
        if (GuiButton({ calPopup.x + 12, calPopup.y + 12, 34, 30 }, "<<")) viewYear--;
        if (GuiButton({ calPopup.x + 50, calPopup.y + 12, 30, 30 }, "<")) { if (--viewMonth < 1) { viewMonth = 12; viewYear--; } }
        if (GuiButton({ calPopup.x + 260, calPopup.y + 12, 30, 30 }, ">")) { if (++viewMonth > 12) { viewMonth = 1; viewYear++; } }
        if (GuiButton({ calPopup.x + 294, calPopup.y + 12, 34, 30 }, ">>")) viewYear++;

        VeChu(TextFormat("Tháng %02d / %04d", viewMonth, viewYear), calPopup.x + 105, calPopup.y + 17, 18, neonGreen);
        const char* dowLabels[7] = { "T2", "T3", "T4", "T5", "T6", "T7", "CN" };
        for (int i = 0; i < 7; i++) VeChu(dowLabels[i], calPopup.x + 26 + i * 44, calPopup.y + 55, 15, neonBlue);

        int r = 0, c = GetDayOfWeekAlgo(1, viewMonth, viewYear), maxDays = GetDaysInMonthAlgo(viewMonth, viewYear);
        Vector2 mouse = GetMousePosition();
        for (int d = 1; d <= maxDays; d++) {
            Rectangle dRect = { calPopup.x + 16 + c * 44.0f, calPopup.y + 80 + r * 40.0f, 40, 36 };
            bool isSelected = (d == selDay && viewMonth == selMonth && viewYear == selYear);
            bool isHover = CheckCollisionPointRec(mouse, dRect);
            DrawRectangleRounded(dRect, 0.2f, 4, isSelected ? neonBlue : (isHover ? bgCardHover : bgCard));
            VeChu(TextFormat("%d", d), dRect.x + (d < 10 ? 15 : 11), dRect.y + 6, 16, isSelected ? bgMain : textWhite);

            if (ScheduleService::HasClassOnDate(schList, ScheduleService::FormatDate(d, viewMonth, viewYear))) {
                DrawCircle((int)(dRect.x + 20), (int)(dRect.y + 30), 3.5f, isSelected ? bgMain : neonGreen);
            }
            if (isHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                selDay = d; selMonth = viewMonth; selYear = viewYear; selectedSchIndex = -1; showCalendarPopup = false;
            }
            if (++c >= 7) { c = 0; r++; }
        }
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && !CheckCollisionPointRec(mouse, calPopup) && !CheckCollisionPointRec(mouse, { 326, 80, 215, 40 })) {
            showCalendarPopup = false;
        }
    }

    // 5. MODAL THÊM / SỬA LỊCH HỌC
    if (showSchModal) {
        DrawRectangle(0, 0, 1200, 800, { 0, 0, 0, 150 }); 
        DrawRectangleRounded({ 400, 75, 450, 665 }, 0.05f, 10, bgMain); DrawRectangleRoundedLines({ 400, 75, 450, 665 }, 0.05f, 10, bgSidebar);
        VeChu(isEditMode ? "CHỈNH SỬA LỊCH HỌC" : "THÊM LỊCH HỌC MỚI", 500, 100, 24, neonGreen);

        VeChu("Ngày học (DD/MM/YYYY):", 450, 145, 16, textWhite); if (GuiTextBox({ 450, 170, 350, 38 }, inputSchDate, 32, editSchDate)) editSchDate = !editSchDate;
        VeChu("Khung giờ (VD: 06:00 - 07:30):", 450, 220, 16, textWhite); if (GuiTextBox({ 450, 245, 350, 38 }, inputSchTime, 64, editSchTime)) editSchTime = !editSchTime;
        VeChu("Tên Lớp (VD: Yoga, Zumba):", 450, 295, 16, textWhite); if (GuiTextBox({ 450, 320, 350, 38 }, inputSchClass, 64, editSchClass)) editSchClass = !editSchClass;
        VeChu("Huấn Luyện Viên:", 450, 370, 16, textWhite); if (GuiTextBox({ 450, 395, 350, 38 }, inputSchTrainer, 64, editSchTrainer)) editSchTrainer = !editSchTrainer;

        if (errorTimer > 0) { VeChu(errorMessage.c_str(), 450, 625, 16, neonRed); errorTimer--; }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 20, 83, 45, 255 })); 
        if (GuiButton({ 480, 660, 130, 45 }, "LƯU LẠI") && !editRoomDropdown && !editStatusDropdown) {
            ServiceResult res = ScheduleService::SaveClass(schList, isEditMode, selectedSchIndex,
                inputSchDate, inputSchTime, inputSchClass, inputSchTrainer,
                roomArr[activeRoomIndex], stArr[activeStatusIndex], selDay, selMonth, selYear);
            if (!res.success) { errorMessage = res.message; errorTimer = 180; }
            else showSchModal = false;
        }
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar)); 
        if (GuiButton({ 640, 660, 130, 45 }, "HỦY") && !editRoomDropdown && !editStatusDropdown) showSchModal = false;
        
        VeChu("Trạng thái:", 450, 545, 16, textWhite); GuiSetStyle(DROPDOWNBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
        if (GuiDropdownBox({ 550, 535, 250, 40 }, statusOptions, &activeStatusIndex, editStatusDropdown)) { editStatusDropdown = !editStatusDropdown; editRoomDropdown = false; }
        VeChu("Phòng Tập:", 450, 475, 16, textWhite);
        if (GuiDropdownBox({ 550, 465, 250, 40 }, roomOptions, &activeRoomIndex, editRoomDropdown)) { editRoomDropdown = !editRoomDropdown; editStatusDropdown = false; }
    }
    GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
}