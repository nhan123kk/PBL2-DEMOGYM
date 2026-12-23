#include "../BLL/AccountManager.h"
#include "../BLL/ServiceResult.h"
#include <algorithm>
#include "SettingsPage.h"
#include "Theme.h"
#include "raygui.h"
#include <string>
#include <cstring>

namespace {
struct SettingsState {
    string notice;
    int noticeTime = 0;
    char oldPass[64] = "";
    char newPass[64] = "";
    char confirmPass[64] = "";
    bool editOld = false, editNew = false, editConfirm = false;

    std::string sysMsg = "";
    int msgTimer = 0;
    Color msgColor = WHITE;

    void PasswordBox(Rectangle r, char *buf, bool &editing) {
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            editing = CheckCollisionPointRec(GetMousePosition(), r);
        if (editing) {
            int n = strlen(buf);
            for (int key = GetCharPressed(); key; key = GetCharPressed())
                if (key >= 32 && key <= 126 && n < 63) {
                    buf[n++] = char(key);
                    buf[n] = 0;
                }
            if (n && IsKeyPressed(KEY_BACKSPACE))
                buf[n - 1] = 0;
        }
        DrawRectangleRec(r, bgSidebar);
        DrawRectangleLinesEx(r, 1, editing ? neonGreen : textGray);
        VeChu((string(min<size_t>(strlen(buf), 25), '*') + (editing ? "|" : "")).c_str(), r.x + 8,
              r.y + 10, 18, textWhite);
    }
    void DrawSettingsPage(AccountManager &am) {
        VeChu("CÀI ĐẶT HỆ THỐNG", 280, 100, 32, textWhite);
        DrawRectangleRounded({280, 160, 870, 550}, 0.05f, 10, bgCard);

        VeChu("THÔNG TIN TÀI KHOẢN", 320, 200, 22, neonGreen);
        DrawLine(320, 235, 1100, 235, {51, 65, 85, 255});

        if (IsLoggedIn()) {
            std::string roleStr = IsAdmin() ? "Quản trị viên (Admin)" : "Nhân viên (Staff)";
            VeChu("Tên đăng nhập:", 320, 260, 18, textGray);
            VeChu(CurrentUsername().c_str(), 500, 260, 20, textWhite);
            VeChu("Quyền hạn:", 320, 310, 18, textGray);
            VeChu(roleStr.c_str(), 500, 310, 20, neonBlue);
        }

        VeChu("ĐỔI MẬT KHẨU", 320, 390, 22, neonOrange);
        DrawLine(320, 425, 1100, 425, {51, 65, 85, 255});

        GuiSetStyle(TEXTBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
        VeChu("Mật khẩu hiện tại:", 320, 460, 18, textWhite);
        PasswordBox({500, 450, 300, 40}, oldPass, editOld);

        VeChu("Mật khẩu mới:", 320, 520, 18, textWhite);
        PasswordBox({500, 510, 300, 40}, newPass, editNew);

        VeChu("Xác nhận MK mới:", 320, 580, 18, textWhite);
        PasswordBox({500, 570, 300, 40}, confirmPass, editConfirm);

        if (msgTimer > 0) {
            VeChu(sysMsg.c_str(), 500, 630, 16, msgColor);
            msgTimer--;
        }

        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({20, 83, 45, 255}));

        if (GuiButton({820, 570, 150, 40}, "CẬP NHẬT")) {
            ServiceResult res = am.changePassword(oldPass, newPass, confirmPass);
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
        if (noticeTime > 0) {
            VeChu(notice.c_str(), 300, 775, 17, neonOrange);
            --noticeTime;
        }
    }
};
} // namespace
void DrawSettingsPage(AccountManager &am) {
    static unsigned long long version = 0;
    static SettingsState state;
    if (version != pageVersion) {
        state = SettingsState{};
        version = pageVersion;
    }
    state.DrawSettingsPage(am);
}
