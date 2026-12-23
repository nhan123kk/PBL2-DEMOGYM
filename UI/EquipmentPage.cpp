#include "../algorithm/StringParsing.h"
#include "../BLL/AccountManager.h"
#include "../BLL/ServiceResult.h"
#include <algorithm>
#include "EquipmentPage.h"
#include "../BLL/EquipmentService.h"
#include "Theme.h"
#include "raygui.h"
#include <cstring>
#include <string>

namespace {
struct EquipmentState {
    string notice;
    int noticeTime = 0;
    GymList<int> filteredIndices;
    string cacheKey;
    bool showEqModal = false, isEditMode = false;
    int selectedEqIndex = -1;
    char inputEqId[64] = "", inputEqName[64] = "", inputEqQty[64] = "";
    bool editEqName = false, editEqQty = false;
    std::string currentFilter = "Tất cả";
    const char *typeOptions = "Máy Cardio;Máy tập Cơ;Tạ tự do;Phụ kiện & Khác;Phụ kiện Gym;Khác";
    int activeTypeIndex = 0;
    bool editTypeDropdown = false;
    const char *statusOptions = "Đang hoạt động;Cần bảo trì;Đã hỏng/Thanh lý";
    int activeStatusIndex = 0;
    bool editStatusDropdown = false;
    float scrollOffset = 0.0f;
    std::string errorMessage = "";
    int errorTimer = 0;
    string deletedName;
    int lastDeletedEqIndex = -1;
    bool canUndoEq = false;
    int undoEqTimer = 0;

    void drawForm(GymApp &app, const char **typeArr, const char **stArr) {
        if (showEqModal) {
            DrawRectangle(0, 0, 1200, 800, {0, 0, 0, 150});
            DrawRectangleRounded({400, 130, 450, 560}, 0.05f, 10, bgMain);
            DrawRectangleRoundedLines({400, 130, 450, 560}, 0.05f, 10, bgSidebar);
            VeChu(isEditMode ? "CHỈNH SỬA THIẾT BỊ" : "THÊM THIẾT BỊ MỚI", 500, 160, 24, neonGreen);

            GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
            VeChu("Mã TB:", 450, 230, 18, textWhite);
            DrawRectangleRounded({550, 220, 250, 40}, 0.1f, 10, {51, 65, 85, 255});
            VeChu(inputEqId, 560, 230, 20, textGray);
            if (!IsAdmin()) GuiDisable();
            VeChu("Tên TB:", 450, 290, 18, textWhite);
            if (GuiTextBox({550, 280, 250, 40}, inputEqName, 64, editEqName))
                editEqName = !editEqName;
            VeChu("Số lượng:", 450, 350, 18, textWhite);
            if (GuiTextBox({550, 340, 250, 40}, inputEqQty, 64, editEqQty))
                editEqQty = !editEqQty;

            if (!IsAdmin()) GuiEnable();
            if (errorTimer > 0) {
                VeChu(errorMessage.c_str(), 450, 535, 16, neonRed);
                errorTimer--;
            }

            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({20, 83, 45, 255}));
            if (GuiButton({480, 560, 130, 45}, "LƯU LẠI") && !editTypeDropdown && !editStatusDropdown) {
                ServiceResult res = app.SaveEquipment(isEditMode, selectedEqIndex, inputEqId, inputEqName,
                    typeArr[activeTypeIndex], inputEqQty, stArr[activeStatusIndex]);
                if (!res.success) {
                    errorMessage = res.message;
                    errorTimer = 180;
                } else
                    showEqModal = false;
            }
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
            if (GuiButton({640, 560, 130, 45}, "HỦY") && !editTypeDropdown && !editStatusDropdown)
                showEqModal = false;

            VeChu("Tình trạng:", 450, 470, 18, textWhite);
            GuiSetStyle(DROPDOWNBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
            if (GuiDropdownBox({550, 460, 250, 40}, statusOptions, &activeStatusIndex,
                               editStatusDropdown)) {
                editStatusDropdown = !editStatusDropdown;
                editTypeDropdown = false;
            }
            VeChu("Phân loại:", 450, 410, 18, textWhite);
            if (!IsAdmin()) VeChu(typeArr[activeTypeIndex],550,410,18,textGray);
            if (IsAdmin() && GuiDropdownBox({550, 400, 250, 40}, typeOptions, &activeTypeIndex, editTypeDropdown)) {
                editTypeDropdown = !editTypeDropdown;
                editStatusDropdown = false;
            }
        }
    }
    void DrawEquipmentPage(GymApp &app) {
        const GymList<Equipment> &eqList = app.getEquipment();
        VeChu("QUẢN LÝ THIẾT BỊ", 280, 60, 32, textWhite);
        EquipmentStats stats = EquipmentService::GetStats(eqList);

        struct DashboardCard {
            Rectangle rect;
            std::string title;
            std::string filterName;
            int count;
        };
        DashboardCard cards[5] = {{{280, 110, 160, 80}, "TẤT CẢ", "Tất cả", stats.all},
                                  {{455, 110, 160, 80}, "MÁY CARDIO", "Máy Cardio", stats.cardio},
                                  {{630, 110, 160, 80}, "MÁY TẬP CƠ", "Máy tập Cơ", stats.strength},
                                  {{805, 110, 160, 80}, "TẠ TỰ DO", "Tạ tự do", stats.freeWeight},
                                  {{980, 110, 160, 80}, "PHỤ KIỆN", "Phụ kiện & Khác", stats.accessory}};

        for (int i = 0; i < 5; i++) {
            bool isCur = (currentFilter == cards[i].filterName);
            DrawRectangleRounded(cards[i].rect, 0.1f, 10, isCur ? Color{20, 83, 45, 255} : bgCard);
            DrawRectangleRoundedLines(cards[i].rect, 0.1f, 10,
                                      isCur ? neonGreen : Color{51, 65, 85, 255});
            if (!showEqModal && CheckCollisionPointRec(GetMousePosition(), cards[i].rect)) {
                DrawRectangleRoundedLines(cards[i].rect, 0.1f, 10, textWhite);
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    currentFilter = cards[i].filterName;
                    scrollOffset = 0.0f;
                    selectedEqIndex = -1;
                }
            }
            VeChu(cards[i].title.c_str(), cards[i].rect.x + 15, cards[i].rect.y + 15, 16, textGray);
            VeChu(TextFormat("%d", cards[i].count), cards[i].rect.x + 15, cards[i].rect.y + 40, 28,
                  textWhite);
        }

        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
        GuiSetStyle(TEXTBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);

        const char *typeArr[] = {"Máy Cardio",      "Máy tập Cơ",   "Tạ tự do",
                                 "Phụ kiện & Khác", "Phụ kiện Gym", "Khác"};
        const char *stArr[] = {"Đang hoạt động", "Cần bảo trì", "Đã hỏng/Thanh lý"};

        if (IsAdmin()) {
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({20, 83, 45, 255}));
            if (GuiButton({730, 210, 130, 45}, "THÊM MỚI") && !showEqModal) {
                showEqModal = true;
                isEditMode = false;
                errorMessage = "";
                editTypeDropdown = editStatusDropdown = false;
                strncpy(inputEqId, EquipmentService::GenerateNextId(eqList).c_str(), 63);
                memset(inputEqName, 0, 64);
                memset(inputEqQty, 0, 64);
                activeTypeIndex = activeStatusIndex = 0;
            }
        }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({124, 45, 18, 255}));
        if (GuiButton({875, 210, 130, 45}, "CHỈNH SỬA") && !showEqModal && selectedEqIndex != -1 &&
            selectedEqIndex < eqList.size()) {
            showEqModal = true;
            isEditMode = true;
            errorMessage = "";
            editTypeDropdown = editStatusDropdown = false;
            strncpy(inputEqId, eqList[selectedEqIndex].getId().c_str(), 63);
            strncpy(inputEqName, eqList[selectedEqIndex].getName().c_str(), 63);
            strncpy(inputEqQty, eqList[selectedEqIndex].getQuantity().c_str(), 63);
            activeTypeIndex = 0;
            for (int i = 0; i < 6; i++)
                if (eqList[selectedEqIndex].getType() == typeArr[i])
                    activeTypeIndex = i;
            activeStatusIndex = 0;
            for (int i = 0; i < 3; i++)
                if (eqList[selectedEqIndex].getStatus() == stArr[i])
                    activeStatusIndex = i;
        }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({127, 29, 29, 255}));
        if (IsAdmin() && GuiButton({1020, 210, 130, 45}, "XÓA") && !showEqModal && selectedEqIndex != -1 &&
            selectedEqIndex < eqList.size()) {
            deletedName = eqList[selectedEqIndex].getName();
            lastDeletedEqIndex = selectedEqIndex;
            canUndoEq = true;
            undoEqTimer = 300;
            app.DeleteEquipment(selectedEqIndex);
            selectedEqIndex = -1;
        }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);

        DrawRectangleRounded({280, 280, 870, 490}, 0.05f, 10, bgCard);
        VeChu("MÃ TB", 310, 300, 18, textGray);
        VeChu("TÊN THIẾT BỊ", 430, 300, 18, textGray);
        VeChu("TRẠNG THÁI", 940, 300, 18, textGray);
        DrawLine(280, 330, 1150, 330, {81, 99, 122, 255});

        string filterKey = currentFilter + ":" + to_string(DataRevision());
        if (cacheKey != filterKey) {
            cacheKey = filterKey;
            filteredIndices = EquipmentService::FilterByType(eqList, currentFilter);

            scrollOffset = 0;
            if (std::find(filteredIndices.begin(), filteredIndices.end(), selectedEqIndex) ==
                filteredIndices.end())
                selectedEqIndex = -1;
        }

        Rectangle listArea = {280, 331, 870, 439};
        float itemHeight = 55.0f;
        if (!showEqModal && CheckCollisionPointRec(GetMousePosition(), listArea))
            scrollOffset += GetMouseWheelMove() * 30.0f;
        float maxScroll = std::min(0.0f, listArea.height - filteredIndices.size() * itemHeight);
        scrollOffset = std::max(maxScroll, std::min(0.0f, scrollOffset));

        BeginUiClip(listArea);
        float startY = 350 + scrollOffset;
        for (int j = 0; j < filteredIndices.size(); j++) {
            int idx = filteredIndices[j];
            if (startY + 45 >= listArea.y && startY - 10 <= listArea.y + listArea.height) {
                Rectangle rowRect = {280, startY - 10, 870, 45};
                if (!showEqModal && CheckCollisionPointRec(GetMousePosition(), rowRect) &&
                    IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                    selectedEqIndex = idx;
                if (selectedEqIndex == idx) {
                    DrawRectangleRec(rowRect, bgCardHover);
                    DrawRectangle(280, startY - 10, 4, 45, neonGreen);
                }

                VeChu(eqList[idx].getId().c_str(), 310, startY, 20, textWhite);
                VeChu(eqList[idx].getName().c_str(), 430, startY, 20, textWhite);
                Color stColor =
                    (eqList[idx].getStatus() == "Đang hoạt động")
                        ? neonGreen
                        : ((eqList[idx].getStatus() == "Cần bảo trì") ? neonOrange
                                                                      : Color{239, 68, 68, 255});
                VeChu(eqList[idx].getStatus().c_str(), 940, startY, 18, stColor);
                DrawLine(280, startY + 40, 1150, startY + 40, {51, 65, 85, 255});
            }
            startY += itemHeight;
        }
        EndScissorMode();

        if (canUndoEq && undoEqTimer > 0 && !showEqModal) {
            undoEqTimer--;
            DrawRectangleRounded({700, 680, 430, 60}, 0.2f, 10, {15, 23, 42, 230});
            DrawRectangleRoundedLines({700, 680, 430, 60}, 0.2f, 10, neonRed);
            VeChu(("Da xoa: " + deletedName).c_str(), 720, 700, 18, textWhite);
            GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({20, 83, 45, 255}));
            if (GuiButton({990, 690, 120, 40}, "HOAN TAC")) {
                app.RestoreEquipment();
                canUndoEq = false;
                undoEqTimer = 0;
                selectedEqIndex = lastDeletedEqIndex;
            }
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
            if (undoEqTimer <= 0)
                canUndoEq = false;
        }

        drawForm(app, typeArr, stArr);
        if (noticeTime > 0) {
            VeChu(notice.c_str(), 300, 775, 17, neonOrange);
            --noticeTime;
        }
    }
};
} // namespace
void DrawEquipmentPage(GymApp &app) {
    static unsigned long long version = 0;
    static EquipmentState state;
    if (version != pageVersion) {
        state = EquipmentState{};
        version = pageVersion;
    }
    state.DrawEquipmentPage(app);
}
