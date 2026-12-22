#include "PTPage.h"
#include "PTService.h"
#include "Theme.h"
#include "raygui.h"
#include "Account.h"
#include <algorithm>
#include <string>
#include <cstring>

extern Account* currentUser;

static char searchBoxPT[64] = "";
static bool searchEditModePT = false;
static int selectedPTIndex = -1; 
static bool showPTModal = false, isEditPTMode = false;      
static bool showPTDetailModal = false; static int detailPTIndex = -1;

static char inputPTId[64] = "", inputPTName[64] = "", inputPTPhone[64] = "";
static bool editPTName = false, editPTPhone = false;

static const char* specOptions = "Thể hình (Gym);Yoga;Boxing;Pilates;Kickboxing";
static int activeSpecIndex = 0; static bool editSpecDropdown = false; 

static const char* shiftOptions = "Ca Sáng (06h-12h);Ca Chiều (12h-18h);Ca Tối (18h-22h);Linh hoạt";
static int activeShiftIndex = 0; static bool editShiftDropdown = false;

static float scrollOffsetPT = 0.0f; static std::string errorMsgPT = ""; static int errorTimerPT = 0;               

static void VeChu(const char* text, float x, float y, float size, Color color) { 
    DrawTextEx(modernFont, text, {x, y}, size, 1, color); 
}

void DrawPTPage(GymList<PersonalTrainer>& ptList) {
    VeChu("QUẢN LÝ HUẤN LUYỆN VIÊN (PT)", 280, 100, 32, textWhite);
    GuiSetStyle(TEXTBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
    GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
    
    bool blockUI = showPTModal || showPTDetailModal;

    if (GuiTextBox({ 280, 150, 300, 40 }, searchBoxPT, 64, searchEditModePT)) searchEditModePT = !searchEditModePT;
    VeChu("Nhập tên / mã PT / chuyên môn...", 290, 160, 16, searchBoxPT[0] == '\0' ? textGray : BLANK);

    if (currentUser != nullptr && currentUser->isAdmin()) {
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 20, 83, 45, 255 })); 
        if (GuiButton({ 700, 150, 130, 40 }, "THÊM MỚI") && !blockUI) { 
            showPTModal = true; isEditPTMode = false; errorMsgPT = ""; 
            editSpecDropdown = editShiftDropdown = false;
            strncpy(inputPTId, PTService::GenerateNextId(ptList).c_str(), 63);
            memset(inputPTName, 0, 64); memset(inputPTPhone, 0, 64);
            activeSpecIndex = activeShiftIndex = 0;
        }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 124, 45, 18, 255 })); 
        if (GuiButton({ 845, 150, 130, 40 }, "CHỈNH SỬA") && !blockUI && selectedPTIndex != -1 && selectedPTIndex < ptList.size()) { 
            showPTModal = true; isEditPTMode = true; errorMsgPT = ""; 
            editSpecDropdown = editShiftDropdown = false;
            strncpy(inputPTId, ptList[selectedPTIndex].getId().c_str(), 63);
            strncpy(inputPTName, ptList[selectedPTIndex].getName().c_str(), 63);
            strncpy(inputPTPhone, ptList[selectedPTIndex].getPhone().c_str(), 63);
            
            std::string spec = ptList[selectedPTIndex].getSpecialty();
            if (ContainsSubstringAlgo(spec, "Yoga")) activeSpecIndex = 1;
            else if (ContainsSubstringAlgo(spec, "Boxing") && !ContainsSubstringAlgo(spec, "Kick")) activeSpecIndex = 2;
            else if (ContainsSubstringAlgo(spec, "Pilates")) activeSpecIndex = 3;
            else if (ContainsSubstringAlgo(spec, "Kickboxing")) activeSpecIndex = 4;
            else activeSpecIndex = 0;

            std::string sh = ptList[selectedPTIndex].getShift();
            if (ContainsSubstringAlgo(sh, "Chiều")) activeShiftIndex = 1;
            else if (ContainsSubstringAlgo(sh, "Tối")) activeShiftIndex = 2;
            else if (ContainsSubstringAlgo(sh, "Linh hoạt")) activeShiftIndex = 3;
            else activeShiftIndex = 0;
        }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 127, 29, 29, 255 })); 
        if (GuiButton({ 990, 150, 120, 40 }, "XÓA") && !blockUI && selectedPTIndex != -1 && selectedPTIndex < ptList.size()) { 
            PTService::DeletePT(ptList, selectedPTIndex);
            selectedPTIndex = -1;
        }
    }

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
    GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);

    DrawRectangleRounded({ 280, 210, 870, 550 }, 0.05f, 10, bgCard);
    VeChu("MÃ PT", 300, 225, 16, textGray); VeChu("HỌ VÀ TÊN PT", 410, 225, 16, textGray);
    VeChu("SỐ ĐIỆN THOẠI", 620, 225, 16, textGray); VeChu("CHUYÊN MÔN", 770, 225, 16, textGray);
    VeChu("CA LÀM VIỆC", 930, 225, 16, textGray); DrawLine(280, 255, 1150, 255, {81, 99, 122, 255});

    GymList<int> filteredIndices = PTService::SearchPTs(ptList, std::string(searchBoxPT));

    Rectangle listArea = { 280, 256, 870, 504 }; float itemHeight = 55.0f;
    if (!blockUI && CheckCollisionPointRec(GetMousePosition(), listArea)) scrollOffsetPT += GetMouseWheelMove() * 30.0f; 
    float maxScroll = std::min(0.0f, listArea.height - filteredIndices.size() * itemHeight);
    scrollOffsetPT = std::max(maxScroll, std::min(0.0f, scrollOffsetPT));

    BeginScissorMode(listArea.x, listArea.y, listArea.width, listArea.height);
    float startY = 275 + scrollOffsetPT;
    for (int i = 0; i < filteredIndices.size(); i++) {
        int actualIndex = filteredIndices[i];
        if (startY + 45 >= listArea.y && startY - 10 <= listArea.y + listArea.height) {
            Rectangle rowRect = { 280, startY - 10, 870, 45 };
            if (!blockUI && CheckCollisionPointRec(GetMousePosition(), rowRect) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) selectedPTIndex = actualIndex; 
            if (selectedPTIndex == actualIndex) { DrawRectangleRec(rowRect, bgCardHover); DrawRectangle(280, startY - 10, 4, 45, neonGreen); }

            VeChu(ptList[actualIndex].getId().c_str(), 300, startY, 18, textWhite);
            VeChu(ptList[actualIndex].getName().c_str(), 410, startY, 18, textWhite);
            VeChu(ptList[actualIndex].getPhone().c_str(), 620, startY, 18, textWhite);
            VeChu(ptList[actualIndex].getSpecialty().c_str(), 770, startY, 18, neonOrange);
            VeChu(ptList[actualIndex].getShift().c_str(), 930, startY, 18, neonGreen);

            Rectangle dotBtnRec = { 1120, startY - 3, 20, 28 };
            bool isDotHovered = !blockUI && CheckCollisionPointRec(GetMousePosition(), dotBtnRec);
            if (isDotHovered) {
                DrawRectangleRounded(dotBtnRec, 0.3f, 6, bgCardHover);
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { detailPTIndex = actualIndex; showPTDetailModal = true; }
            }
            float dotX = dotBtnRec.x + dotBtnRec.width / 2.0f;
            for (int d = 0; d < 3; d++) DrawCircle(dotX, dotBtnRec.y + 7 + d * 7, 2.5f, isDotHovered ? neonGreen : textGray);

            DrawLine(280, startY + 40, 1150, startY + 40, {51, 65, 85, 255});
        }
        startY += itemHeight;
    }
    EndScissorMode(); 

    // --- POPUP CHI TIẾT PT (Đa hình động Person* -> PersonalTrainer) ---
    if (showPTDetailModal && detailPTIndex >= 0 && detailPTIndex < ptList.size()) {
        PersonalTrainer& pt = ptList[detailPTIndex];
        Person* personPtr = &pt;

        DrawRectangle(0, 0, 1200, 800, { 0, 0, 0, 170 });
        Rectangle popupRec = { 380, 180, 470, 410 };
        DrawRectangleRounded(popupRec, 0.05f, 10, bgMain); DrawRectangleRoundedLines(popupRec, 0.05f, 10, neonGreen);
        VeChu("THÔNG TIN CHI TIẾT PT", popupRec.x + 100, popupRec.y + 25, 22, neonGreen);
        DrawLine(popupRec.x + 30, popupRec.y + 60, popupRec.x + popupRec.width - 30, popupRec.y + 60, { 51, 65, 85, 255 });

        float lblX = popupRec.x + 40, valX = popupRec.x + 200, currY = popupRec.y + 80, lineSpacing = 45.0f;
        VeChu("Mã PT:", lblX, currY, 18, textGray); VeChu(personPtr->getId().c_str(), valX, currY, 18, textWhite); currY += lineSpacing;
        VeChu("Họ và Tên:", lblX, currY, 18, textGray); VeChu(personPtr->getName().c_str(), valX, currY, 18, textWhite); currY += lineSpacing;
        VeChu("Số điện thoại:", lblX, currY, 18, textGray); VeChu(personPtr->getPhone().c_str(), valX, currY, 18, textWhite); currY += lineSpacing;
        VeChu("Phân loại (OOP):", lblX, currY, 18, textGray); VeChu(personPtr->getRoleDescription().c_str(), valX, currY, 18, neonOrange); currY += lineSpacing;
        VeChu("Ca làm việc:", lblX, currY, 18, textGray); VeChu(pt.getShift().c_str(), valX, currY, 18, neonGreen); currY += lineSpacing;

        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 51, 65, 85, 255 }));
        if (GuiButton({ popupRec.x + 170, popupRec.y + 340, 130, 42 }, "ĐÓNG")) showPTDetailModal = false;
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
    }

    // --- MODAL THÊM / SỬA PT ---
    if (showPTModal) {
        DrawRectangle(0, 0, 1200, 800, { 0, 0, 0, 150 }); 
        float mX = 380, mY = 130;
        Rectangle modalRec = { mX, mY, 480, 530 };
        DrawRectangleRounded(modalRec, 0.05f, 10, bgMain); DrawRectangleRoundedLines(modalRec, 0.05f, 10, bgSidebar);
        VeChu(isEditPTMode ? "CHỈNH SỬA PT" : "THÊM PT MỚI", mX + 160, mY + 25, 24, neonGreen);
        DrawLine(mX + 30, mY + 60, mX + modalRec.width - 30, mY + 60, { 51, 65, 85, 255 });

        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
        float startY = mY + 90;
        VeChu("Mã PT:", mX + 50, startY + 10, 18, textWhite); DrawRectangleRounded({mX + 180, startY, 250, 40}, 0.1f, 10, {51, 65, 85, 255}); VeChu(inputPTId, mX + 190, startY + 10, 18, textGray);

        startY += 65;
        VeChu("Họ Tên:", mX + 50, startY + 10, 18, textWhite); if (GuiTextBox({ mX + 180, startY, 250, 40 }, inputPTName, 64, editPTName)) { editPTName = !editPTName; editPTPhone = false; }

        startY += 65;
        VeChu("SĐT:", mX + 50, startY + 10, 18, textWhite); if (GuiTextBox({ mX + 180, startY, 250, 40 }, inputPTPhone, 64, editPTPhone)) { editPTPhone = !editPTPhone; editPTName = false; }
        FilterDigitsOnly(inputPTPhone, 10);

        if (errorTimerPT > 0) { VeChu(errorMsgPT.c_str(), mX + 45, mY + 430, 16, neonRed); errorTimerPT--; }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 20, 83, 45, 255 })); 
        if (GuiButton({ mX + 80, mY + 460, 140, 45 }, "LƯU LẠI") && !editSpecDropdown && !editShiftDropdown) {
            const char* specs[] = {"Thể hình (Gym)", "Yoga", "Boxing", "Pilates", "Kickboxing"};
            const char* shifts[] = {"Ca Sáng (06h-12h)", "Ca Chiều (12h-18h)", "Ca Tối (18h-22h)", "Linh hoạt"};
            ServiceResult res = PTService::SavePT(ptList, isEditPTMode, selectedPTIndex, inputPTId, inputPTName, inputPTPhone, specs[activeSpecIndex], shifts[activeShiftIndex]);
            if (!res.success) { errorMsgPT = res.message; errorTimerPT = 180; }
            else showPTModal = false;
        }
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar)); 
        if (GuiButton({ mX + 260, mY + 460, 140, 45 }, "HỦY") && !editSpecDropdown && !editShiftDropdown) showPTModal = false;

        float shiftY = startY + 130;
        VeChu("Ca làm việc:", mX + 50, shiftY + 10, 18, textWhite); GuiSetStyle(DROPDOWNBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
        if (GuiDropdownBox({ mX + 180, shiftY, 250, 40 }, shiftOptions, &activeShiftIndex, editShiftDropdown)) { editShiftDropdown = !editShiftDropdown; if (editShiftDropdown) editSpecDropdown = false; }

        float specY = startY + 65;
        VeChu("Chuyên môn:", mX + 50, specY + 10, 18, textWhite);
        if (GuiDropdownBox({ mX + 180, specY, 250, 40 }, specOptions, &activeSpecIndex, editSpecDropdown)) { editSpecDropdown = !editSpecDropdown; if (editSpecDropdown) editShiftDropdown = false; } 
    }
}