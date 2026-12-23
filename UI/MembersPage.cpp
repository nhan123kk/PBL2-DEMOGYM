#include "../algorithm/StringParsing.h"
#include "../BLL/AccountManager.h"
#include "../BLL/ServiceResult.h"
#include <algorithm>
#include "MembersPage.h"
#include "../BLL/MemberService.h"
#include "Theme.h"
#include "raygui.h"
#include <string>
#include <cstring>

namespace {
struct MembersState {
    string notice;
    int noticeTime = 0;
    GymList<int> filteredIndices;
    string cacheKey;
    char searchBox[64] = "";
    bool searchEditMode = false;
    int selectedMemberIndex = -1;
    bool showModal = false, isEditMode = false;
    bool showDetailModal = false;
    int detailMemberIndex = -1;
    bool showRenewModal = false;
    int renewPlanIndex = 0;
    bool renewPlanDropdown = false;
    bool filterActive = true, filterAlmost = true, filterExpired = true, filterPending = true;

    char inputId[64] = "", inputName[64] = "", inputPhone[64] = "";
    bool editName = false, editPhone = false;
    string planOptions;
    MembersState() {
        for (const MembershipPlan &plan : plans) {
            if (!planOptions.empty())
                planOptions += ";";
            planOptions += plan.name;
        }
    }
    int activePlanIndex = 0;
    bool editPlanDropdown = false;
    float scrollOffset = 0.0f;
    std::string errorMessage = "";
    int errorTimer = 0;

    string deletedName;
    bool canUndo = false;
    int undoTimer = 0;

    void drawRenew(GymApp &app, const char **planArr) {
        const GymList<Member> &memberList = app.getMembers();
        if (showRenewModal && selectedMemberIndex >= 0 && selectedMemberIndex < memberList.size()) {
            const Member &m = memberList[selectedMemberIndex];
            DrawRectangle(0, 0, 1200, 800, {0, 0, 0, 170});
            Rectangle renewRec = {400, 180, 440, 360};
            DrawRectangleRounded(renewRec, 0.05f, 10, bgMain);
            DrawRectangleRoundedLines(renewRec, 0.05f, 10, neonOrange);
            VeChu("GIA HẠN / ĐĂNG KÝ GÓI MỚI", renewRec.x + 65, renewRec.y + 25, 22, neonOrange);
            DrawLine(renewRec.x + 30, renewRec.y + 60, renewRec.x + renewRec.width - 30, renewRec.y + 60,
                     {51, 65, 85, 255});

            float rLblX = renewRec.x + 35, rValX = renewRec.x + 160, rY = renewRec.y + 85,
                  rSpacing = 38.0f;
            VeChu("Hội viên:", rLblX, rY, 18, textGray);
            VeChu(m.getName().c_str(), rValX, rY, 18, textWhite);
            rY += rSpacing;
            VeChu("Mã HV:", rLblX, rY, 18, textGray);
            VeChu(m.getId().c_str(), rValX, rY, 18, textWhite);
            rY += rSpacing;
            VeChu("Hạn cũ đến:", rLblX, rY, 18, textGray);
            VeChu(m.pending() ? "--" : m.getEndDate().c_str(), rValX, rY, 18, textWhite);
            rY += rSpacing;

            GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({20, 83, 45, 255}));
            if (GuiButton({renewRec.x + 30, renewRec.y + 285, 110, 42}, "XÁC NHẬN") &&
                !renewPlanDropdown) {
                ServiceResult result = app.RenewPlan(selectedMemberIndex,
                                                       planArr[renewPlanIndex]);
                notice = result.success ? "Đã tạo hóa đơn chờ trong Payment." : result.message;
                noticeTime = 240;
                showRenewModal = false;
            }

            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({185, 28, 28, 255}));
            VeChu("Thu tiền ở Payment",renewRec.x+145,renewRec.y+299,14,textGray);
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
            if (GuiButton({renewRec.x + 290, renewRec.y + 285, 110, 42}, "HỦY") && !renewPlanDropdown)
                showRenewModal = false;

            VeChu("Chọn gói mới:", rLblX, rY, 18, textGray);
            GuiSetStyle(DROPDOWNBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
            if (GuiDropdownBox({rValX, rY - 3, 240, 38}, planOptions.c_str(), &renewPlanIndex,
                               renewPlanDropdown))
                renewPlanDropdown = !renewPlanDropdown;
        }
    }
    void drawDetails(const GymList<Member> &memberList) {
        if (showDetailModal && detailMemberIndex >= 0 && detailMemberIndex < memberList.size()) {
            const Member &m = memberList[detailMemberIndex];
            const Person *personPtr = &m;

            DrawRectangle(0, 0, 1200, 800, {0, 0, 0, 170});
            Rectangle popupRec = {380, 160, 470, 480};
            DrawRectangleRounded(popupRec, 0.05f, 10, bgMain);
            DrawRectangleRoundedLines(popupRec, 0.05f, 10, neonGreen);
            VeChu("THÔNG TIN CHI TIẾT HỘI VIÊN", popupRec.x + 50, popupRec.y + 25, 22, neonGreen);
            DrawLine(popupRec.x + 30, popupRec.y + 60, popupRec.x + popupRec.width - 30, popupRec.y + 60,
                     {51, 65, 85, 255});

            float lblX = popupRec.x + 40, valX = popupRec.x + 200, currY = popupRec.y + 80,
                  lineSpacing = 38.0f;
            VeChu("Mã Hội Viên:", lblX, currY, 18, textGray);
            VeChu(personPtr->getId().c_str(), valX, currY, 18, textWhite);
            currY += lineSpacing;
            VeChu("Họ và Tên:", lblX, currY, 18, textGray);
            VeChu(personPtr->getName().c_str(), valX, currY, 18, textWhite);
            currY += lineSpacing;
            VeChu("Số điện thoại:", lblX, currY, 18, textGray);
            VeChu(personPtr->getPhone().c_str(), valX, currY, 18, textWhite);
            currY += lineSpacing;
            VeChu("Phân loại (OOP):", lblX, currY, 18, textGray);
            VeChu(personPtr->getRoleDescription().c_str(), valX, currY, 18, neonBlue);
            currY += lineSpacing;
            VeChu("Ngày bắt đầu:", lblX, currY, 18, textGray);
            VeChu(m.pending() ? "--" : m.getStartDate().c_str(), valX, currY, 18, textWhite);
            currY += lineSpacing;
            VeChu("Ngày kết thúc:", lblX, currY, 18, textGray);
            VeChu(m.pending() ? "--" : m.getEndDate().c_str(), valX, currY, 18, textWhite);
            currY += lineSpacing;

            int daysLeft = MemberService::RemainingDays(m);
            MemberStatus status = MemberService::GetStatus(m);
            Color daysColor = status == MemberStatus::Active ? neonGreen :
                (status == MemberStatus::AlmostExpired ? neonRed : textGray);
            VeChu("Thời gian còn lại:", lblX, currY, 18, textGray);
            std::string daysText = m.pending() ? "Chưa kích hoạt" : (daysLeft > 0) ? (std::to_string(daysLeft) + " ngày")
                                                  : ("Hết hạn (" + std::to_string(daysLeft) + " ngày)");
            VeChu(daysText.c_str(), valX, currY, 18, daysColor);
            currY += lineSpacing;

            VeChu("Trạng thái:", lblX, currY, 18, textGray);
            const char *stStr = m.pending() ? "Chờ thanh toán" : (status == MemberStatus::Active)
                                    ? "Active (Đang tập)"
                                    : ((status == MemberStatus::AlmostExpired) ? "Almost Expired (Gần hết)"
                                                                         : "Expired (Hết hạn)");
            VeChu(stStr, valX, currY, 18, daysColor);

            GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({51, 65, 85, 255}));
            if (GuiButton({popupRec.x + 170, popupRec.y + 415, 130, 42}, "ĐÓNG"))
                showDetailModal = false;
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
        }
    }
    void drawForm(GymApp &app, const char **planArr) {
        if (showModal) {
            DrawRectangle(0, 0, 1200, 800, {0, 0, 0, 150});
            DrawRectangleRounded({400, 150, 450, 500}, 0.05f, 10, bgMain);
            DrawRectangleRoundedLines({400, 150, 450, 500}, 0.05f, 10, bgSidebar);
            VeChu(isEditMode ? "CHỈNH SỬA HỘI VIÊN" : "THÊM HỘI VIÊN MỚI", 520, 180, 24, neonGreen);

            GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
            VeChu("Mã HV:", 450, 260, 20, textWhite);
            DrawRectangleRounded({550, 250, 250, 40}, 0.1f, 10, {51, 65, 85, 255});
            VeChu(inputId, 560, 260, 20, textGray);
            VeChu("Họ Tên:", 450, 320, 20, textWhite);
            if (GuiTextBox({550, 310, 250, 40}, inputName, 64, editName)) {
                editName = !editName;
                editPhone = false;
            }
            VeChu("SĐT:", 450, 380, 20, textWhite);
            if (GuiTextBox({550, 370, 250, 40}, inputPhone, 64, editPhone)) {
                editPhone = !editPhone;
                editName = false;
            }

            if (errorTimer > 0) {
                VeChu(errorMessage.c_str(), 435, 485, 16, neonRed);
                errorTimer--;
            }

            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({20, 83, 45, 255}));
            if (GuiButton({480, 520, 130, 45}, "LƯU LẠI") && !editPlanDropdown) {
                ServiceResult res =
                    isEditMode
                        ? app.EditMember(selectedMemberIndex, inputId,
                                                    inputName, inputPhone, planArr[activePlanIndex])
                        : app.AddMember(inputId, inputName, inputPhone,
                                                   planArr[activePlanIndex]);
                if (!res.success) {
                    errorMessage = res.message;
                    errorTimer = 180;
                } else {
                    showModal = false;
                    if (!isEditMode) { notice="Đã tạo hóa đơn. Mở Payment để thu tiền."; noticeTime=240; }
                }
            }
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
            if (GuiButton({640, 520, 130, 45}, "HỦY") && !editPlanDropdown)
                showModal = false;

            VeChu("Gói Tập:", 450, 440, 20, textWhite);
            GuiSetStyle(DROPDOWNBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
            if (isEditMode)
                VeChu("Đổi gói tại mục Gia hạn", 550, 440, 18, textGray);
            else if (GuiDropdownBox({550, 430, 250, 40}, planOptions.c_str(), &activePlanIndex,
                                    editPlanDropdown))
                editPlanDropdown = !editPlanDropdown;
        }
    }
    void DrawMembersPage(GymApp &app) {
        const GymList<Member> &memberList = app.getMembers();
        VeChu("QUẢN LÝ HỘI VIÊN", 280, 100, 32, textWhite);
        GuiSetStyle(TEXTBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);

        bool blockUI = showModal || showDetailModal || showRenewModal;
        const char *planArr[] = {plans[0].name, plans[1].name, plans[2].name, plans[3].name};

        if (!blockUI && GuiTextBox({280, 150, 250, 40}, searchBox, 64, searchEditMode))
            searchEditMode = !searchEditMode;
        VeChu("Nhập tên / mã...", 290, 160, 16, searchBox[0] == '\0' ? textGray : BLANK);

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({180, 83, 9, 255}));
        if (GuiButton({560, 150, 120, 40}, "GIA HẠN") && !blockUI && selectedMemberIndex != -1 &&
            selectedMemberIndex < memberList.size()) {
            showRenewModal = true;
            renewPlanIndex = 0;
            renewPlanDropdown = false;
        }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({20, 83, 45, 255}));
        if (GuiButton({695, 150, 130, 40}, "THÊM MỚI") && !blockUI) {
            showModal = true;
            isEditMode = false;
            errorMessage = "";
            editPlanDropdown = false;
            strncpy(inputId, MemberService::GenerateNextId(memberList).c_str(), 63);
            memset(inputName, 0, sizeof(inputName));
            memset(inputPhone, 0, sizeof(inputPhone));
            activePlanIndex = 0;
        }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({124, 45, 18, 255}));
        if (GuiButton({840, 150, 130, 40}, "CHỈNH SỬA") && !blockUI && selectedMemberIndex != -1 &&
            selectedMemberIndex < memberList.size()) {
            showModal = true;
            isEditMode = true;
            errorMessage = "";
            editPlanDropdown = false;
            strncpy(inputId, memberList[selectedMemberIndex].getId().c_str(), 63);
            strncpy(inputName, memberList[selectedMemberIndex].getName().c_str(), 63);
            strncpy(inputPhone, memberList[selectedMemberIndex].getPhone().c_str(), 63);
            activePlanIndex = 0;
        }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({127, 29, 29, 255}));
        if (IsAdmin() && GuiButton({985, 150, 120, 40}, "XÓA") && !blockUI && selectedMemberIndex != -1 &&
            selectedMemberIndex < memberList.size()) {
            deletedName = memberList[selectedMemberIndex].getName();
            ServiceResult result=app.DeleteMember(selectedMemberIndex);
            canUndo=result.success;
            undoTimer=300;
            if (!result.success) { notice=result.message; noticeTime=280; }
            selectedMemberIndex = -1;
        }

        VeChu("Bộ lọc:", 280, 206, 18, textGray);
        GuiSetStyle(CHECKBOX, TEXT_ALIGNMENT, TEXT_ALIGN_RIGHT);
        if (!blockUI) {
            GuiCheckBox({360, 205, 20, 20}, " Đang tập (Xanh)", &filterActive);
            GuiCheckBox({540, 205, 20, 20}, " Gần hết hạn (Đỏ)", &filterAlmost);
            GuiCheckBox({730, 205, 20, 20}, " Hết hạn (Xám)", &filterExpired);
            GuiCheckBox({890,205,20,20}," Chờ thanh toán",&filterPending);
        }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);

        DrawRectangleRounded({280, 240, 870, 520}, 0.05f, 10, bgCard);
        VeChu("MÃ HV", 300, 255, 16, textGray);
        VeChu("HỌ TÊN", 410, 255, 16, textGray);
        VeChu("SĐT", 620, 255, 16, textGray);
        VeChu("GÓI TẬP", 770, 255, 16, textGray);
        VeChu("CÒN LẠI", 910, 255, 16, textGray);
        VeChu("TRẠNG THÁI", 1020, 255, 16, textGray);
        DrawLine(280, 285, 1150, 285, {81, 99, 122, 255});

        string filterKey = string(searchBox) + GetTodayDateString() + to_string(filterActive) +
                           to_string(filterAlmost) + to_string(filterExpired) + to_string(filterPending) + ":" +
                           to_string(DataRevision());
        if (cacheKey != filterKey) {
            cacheKey = filterKey;
            filteredIndices = MemberService::SearchAndFilter(memberList, std::string(searchBox),
                                                             filterActive, filterAlmost, filterExpired, filterPending);
            scrollOffset = 0;
            if (std::find(filteredIndices.begin(), filteredIndices.end(), selectedMemberIndex) ==
                filteredIndices.end())
                selectedMemberIndex = -1;
        }

        Rectangle listArea = {280, 286, 870, 474};
        float itemHeight = 55.0f;
        if (!blockUI && CheckCollisionPointRec(GetMousePosition(), listArea))
            scrollOffset += GetMouseWheelMove() * 30.0f;
        float maxScroll = std::min(0.0f, listArea.height - filteredIndices.size() * itemHeight);
        scrollOffset = std::max(maxScroll, std::min(0.0f, scrollOffset));

        BeginUiClip(listArea);
        float startY = 305 + scrollOffset;
        for (int i = 0; i < filteredIndices.size(); i++) {
            int actualIndex = filteredIndices[i];
            if (startY + 45 >= listArea.y && startY - 10 <= listArea.y + listArea.height) {
                Rectangle rowRect = {280, startY - 10, 870, 45};
                if (!blockUI && CheckCollisionPointRec(GetMousePosition(), rowRect) &&
                    IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                    selectedMemberIndex = actualIndex;
                if (selectedMemberIndex == actualIndex) {
                    DrawRectangleRec(rowRect, bgCardHover);
                    DrawRectangle(280, startY - 10, 4, 45, neonGreen);
                }

                VeChu(memberList[actualIndex].getId().c_str(), 300, startY, 18, textWhite);
                VeChu(memberList[actualIndex].getName().c_str(), 410, startY, 18, textWhite);
                VeChu(memberList[actualIndex].getPhone().c_str(), 620, startY, 18, textWhite);
                VeChu(memberList[actualIndex].getType().c_str(), 770, startY, 18, textWhite);

                int daysLeft = MemberService::RemainingDays(memberList[actualIndex]);
                MemberStatus status = MemberService::GetStatus(memberList[actualIndex]);
                Color badgeBg, badgeTextClr, daysColor;
                const char *statusStr;
                std::string daysStr;

                if (status == MemberStatus::Pending) {
                    badgeBg = {120,53,15,255};
                    badgeTextClr = neonOrange;
                    statusStr = "Chờ thu";
                    daysStr = "--";
                    daysColor = neonOrange;
                } else if (status == MemberStatus::Active) {
                    badgeBg = {20, 83, 45, 255};
                    badgeTextClr = neonGreen;
                    statusStr = "Active";
                    daysStr = std::to_string(daysLeft) + " ngày";
                    daysColor = textWhite;
                } else if (status == MemberStatus::AlmostExpired) {
                    badgeBg = {185, 28, 28, 255};
                    badgeTextClr = {254, 202, 202, 255};
                    statusStr = "Almost Expired";
                    daysStr = std::to_string(daysLeft) + " ngày";
                    daysColor = neonRed;
                } else {
                    badgeBg = {71, 85, 105, 255};
                    badgeTextClr = textWhite;
                    statusStr = "Expired";
                    daysStr = "Đã hết hạn";
                    daysColor = textGray;
                }

                VeChu(daysStr.c_str(), 910, startY, 18, daysColor);

                Rectangle statusRec = {1010, startY - 3, 105, 28};
                DrawRectangleRounded(statusRec, 0.4f, 8, badgeBg);
                Vector2 textSize = MeasureTextEx(modernFont, statusStr, 14, 1);
                VeChu(statusStr, statusRec.x + (statusRec.width - textSize.x) / 2.0f,
                      statusRec.y + (statusRec.height - textSize.y) / 2.0f, 14, badgeTextClr);

                Rectangle dotBtnRec = {1120, startY - 3, 20, 28};
                bool isDotHovered = !blockUI && CheckCollisionPointRec(GetMousePosition(), dotBtnRec);
                if (isDotHovered) {
                    DrawRectangleRounded(dotBtnRec, 0.3f, 6, bgCardHover);
                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                        detailMemberIndex = actualIndex;
                        showDetailModal = true;
                    }
                }
                float dotX = dotBtnRec.x + dotBtnRec.width / 2.0f;
                for (int d = 0; d < 3; d++)
                    DrawCircle(dotX, dotBtnRec.y + 7 + d * 7, 2.5f, isDotHovered ? neonGreen : textGray);

                DrawLine(280, startY + 40, 1150, startY + 40, {51, 65, 85, 255});
            }
            startY += itemHeight;
        }
        EndScissorMode();

        if (canUndo && undoTimer > 0 && !blockUI) {
            undoTimer--;
            DrawRectangleRounded({700, 680, 430, 60}, 0.2f, 10, {15, 23, 42, 230});
            DrawRectangleRoundedLines({700, 680, 430, 60}, 0.2f, 10, neonOrange);
            VeChu(("Đã xóa: " + deletedName).c_str(), 720, 700, 18, textWhite);
            GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({20, 83, 45, 255}));
            if (GuiButton({990, 690, 120, 40}, "HOÀN TÁC")) {
                ServiceResult result = app.RestoreMember();
                if (!result.success) {
                    notice = result.message;
                    noticeTime = 240;
                }
                canUndo = false;
                undoTimer = 0;
                selectedMemberIndex = -1;
            }
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
            if (undoTimer <= 0)
                canUndo = false;
        }

        // --- POPUP GIA HẠN / HỦY GÓI ---
        drawRenew(app, planArr);

        // --- POPUP CHI TIẾT (Đa hình động Person* -> Member) ---
        drawDetails(memberList);

        // --- MODAL THÊM / SỬA HỘI VIÊN ---
        drawForm(app, planArr);
        if (noticeTime > 0) {
            VeChu(notice.c_str(), 300, 775, 17, neonOrange);
            --noticeTime;
        }
    }
};
} // namespace
void DrawMembersPage(GymApp &app) {
    static unsigned long long version = 0;
    static MembersState state;
    if (version != pageVersion) {
        state = MembersState{};
        version = pageVersion;
    }
    state.DrawMembersPage(app);
}
