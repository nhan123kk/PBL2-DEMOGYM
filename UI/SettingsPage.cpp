#include "SettingsPage.h"
#include "Theme.h"
#include "raygui.h"
#include <string>
#include <cstring>

extern Account* currentUser; 

static char oldPass[64] = "";
static char newPass[64] = "";
static char confirmPass[64] = "";
static bool editOld = false, editNew = false, editConfirm = false;

static std::string sysMsg = "";
static int msgTimer = 0;
static Color msgColor = WHITE;

static void VeChu(const char* text, float x, float y, float size, Color color) { 
    DrawTextEx(modernFont, text, {x, y}, size, 1, color); 
}

void DrawSettingsPage(AccountManager& am) {
    VeChu("CÀI ĐẶT HỆ THỐNG", 280, 100, 32, textWhite);
    DrawRectangleRounded({ 280, 160, 870, 550 }, 0.05f, 10, bgCard);
    
    VeChu("THÔNG TIN TÀI KHOẢN", 320, 200, 22, neonGreen);
    DrawLine(320, 235, 1100, 235, {51, 65, 85, 255});

    if (currentUser != nullptr) {
        std::string roleStr = currentUser->isAdmin() ? "Quản trị viên (Admin)" : "Nhân viên (Staff)";
        VeChu("Tên đăng nhập:", 320, 260, 18, textGray);
        VeChu(currentUser->getUsername().c_str(), 500, 260, 20, textWhite);
        VeChu("Quyền hạn:", 320, 310, 18, textGray);
        VeChu(roleStr.c_str(), 500, 310, 20, neonBlue);
    }

    VeChu("ĐỔI MẬT KHẨU", 320, 390, 22, neonOrange);
    DrawLine(320, 425, 1100, 425, {51, 65, 85, 255});

    GuiSetStyle(TEXTBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
    VeChu("Mật khẩu hiện tại:", 320, 460, 18, textWhite);
    if (GuiTextBox({ 500, 450, 300, 40 }, oldPass, 64, editOld)) editOld = !editOld;

    VeChu("Mật khẩu mới:", 320, 520, 18, textWhite);
    if (GuiTextBox({ 500, 510, 300, 40 }, newPass, 64, editNew)) editNew = !editNew;

    VeChu("Xác nhận MK mới:", 320, 580, 18, textWhite);
    if (GuiTextBox({ 500, 570, 300, 40 }, confirmPass, 64, editConfirm)) editConfirm = !editConfirm;

    if (msgTimer > 0) { VeChu(sysMsg.c_str(), 500, 630, 16, msgColor); msgTimer--; }

    GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({ 20, 83, 45, 255 })); 

    if (GuiButton({ 820, 570, 150, 40 }, "CẬP NHẬT")) {
        ServiceResult res = am.changePassword(currentUser, oldPass, newPass, confirmPass);
        sysMsg = res.message;
        msgColor = res.success ? neonGreen : neonRed;
        msgTimer = 240;
        if (res.success) {
            memset(oldPass, 0, sizeof(oldPass));
            memset(newPass, 0, sizeof(newPass));
            memset(confirmPass, 0, sizeof(confirmPass));
            editOld = editNew = editConfirm = false;
        }
    }
    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
}