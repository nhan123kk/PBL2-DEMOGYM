#include "raylib.h"
#include <algorithm>
#include <stdexcept> 

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#define RAYGUI_IMPLEMENTATION
#include "UI/raygui.h"
#undef RAYGUI_IMPLEMENTATION
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// =========================================================
// NHÚNG CÁC MODULE
// =========================================================
#include "UI/Theme.h"
#include "BLL/GymApp.h"

#include "UI/Dashboard.h"
#include "UI/VisitsPage.h"
#include "UI/MembersPage.h"
#include "UI/PTPage.h" 
#include "UI/SchedulePage.h"
#include "UI/EquipmentPage.h"
#include "UI/PaymentPage.h"
#include "UI/SettingsPage.h"
#include "BLL/AccountManager.h"
#include "UI/LoginPage.h"

using namespace std;

// Biến toàn cục

Font modernFont;

// ==========================================
// HÀM MAIN CHÍNH
// ==========================================
int runApp() {
    GymApp app;
    app.start();
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1200, 800, "Paradise Gym - Modern Dark Fitness");
    SetWindowMinSize(1200, 800);
    SetTargetFPS(60);



    LoginPage loginPage;

    const int virtualWidth = 1200;
    const int virtualHeight = 800;


    const char *vnChars =
        "aáàảãạăắằẳẵặâấầẩẫậeéèẻẽẹêếềểễệiíìỉĩịoóòỏõọôốồổỗộơớờởỡợuúùủũụưứừửữựyýỳỷỹỵđAÁÀẢÃẠĂẮẰẲẴẶÂẤẦẨẪẬEÉÈẺ"
        "ẼẸÊẾỀỂỄỆIÍÌỈĨỊOÓÒỎÕỌÔỐỒỔỖỘƠỚỜỞỠỢUÚÙỦŨỤƯỨỪỬỮỰYÝỲỶỸỴĐ "
        "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()-=_+[]{}|;':\",./<>?`~";
    int codepointCount = 0;
    int *codepoints = LoadCodepoints(vnChars, &codepointCount);
    const char *fontPath =
        FileExists("resources/font.ttf") ? "resources/font.ttf" : "C:/Windows/Fonts/segoeuib.ttf";
#ifndef _WIN32
    if (!FileExists(fontPath))
        fontPath = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
#endif
    modernFont = LoadFontEx(fontPath, 72, codepoints, codepointCount);
    UnloadCodepoints(codepoints);
    if (modernFont.texture.id != GetFontDefault().texture.id) {
        GenTextureMipmaps(&modernFont.texture);
        SetTextureFilter(modernFont.texture, TEXTURE_FILTER_TRILINEAR);
    }

    GuiSetFont(modernFont);
    GuiSetStyle(DEFAULT, TEXT_SIZE, 20);
    GuiSetStyle(BUTTON, BORDER_WIDTH, 0);
    GuiSetStyle(BUTTON, TEXT_COLOR_NORMAL, ColorToInt(textWhite));
    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
    GuiSetStyle(BUTTON, BASE_COLOR_FOCUSED, ColorToInt(bgCardHover));
    GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);

    Page currentPage = DASHBOARD;

    while (!WindowShouldClose()) {
        app.refreshDay();
        if (IsKeyPressed(KEY_F11))
            ToggleBorderlessWindowed();

        if (GetScreenWidth() <= 0 || GetScreenHeight() <= 0) {
            WaitTime(0.05);
            continue;
        }
        float scale =
            std::min((float)GetScreenWidth() / virtualWidth, (float)GetScreenHeight() / virtualHeight);
        // Giữ bố cục 1200 x 800, vẽ trực tiếp ở độ phân giải cửa sổ.
        int left = (int)std::round((GetScreenWidth() - virtualWidth * scale) / 2);
        int top = (int)std::round((GetScreenHeight() - virtualHeight * scale) / 2);
        uiCamera.offset = {(float)left, (float)top};
        uiCamera.zoom = scale;
        SetMouseOffset(-left, -top);
        SetMouseScale(1.0f / scale, 1.0f / scale);

        BeginDrawing();
        ClearBackground({10, 15, 25, 255});
        BeginMode2D(uiCamera);
        DrawRectangle(0, 0, virtualWidth, virtualHeight, bgMain);

        if (!IsLoggedIn()) {
            loginPage.Draw(app.accounts());
        } else {
            DrawRectangle(0, 0, 240, virtualHeight, bgSidebar);
            VeChu("PARADISE GYM", 20, 30, 24, neonGreen);

            struct MenuItem { Page page; const char *label; };
            const MenuItem menu[] = {
                {DASHBOARD, "TỔNG QUAN"}, {VISITS, "QUẢN LÝ RA VÀO"},
                {MEMBERS, "HỘI VIÊN"}, {PAYMENT, "THANH TOÁN"},
                {SCHEDULE, "LỊCH HỌC"}, {PT_PAGE, "HUẤN LUYỆN VIÊN"},
                {EQUIPMENT, "THIẾT BỊ"}, {HISTORY, "NHẬT KÝ"}, {SETTINGS, "CÀI ĐẶT"}
            };
            float menuY = 100;
            GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
            for (const MenuItem &item : menu) {
                if (item.page == HISTORY && !IsAdmin()) continue;
                bool locked = item.page == SETTINGS && !IsAdmin();
                Rectangle area = {10, menuY, 220, 50};
                bool hover = !locked && CheckCollisionPointRec(GetMousePosition(), area);
                bool active = item.page == currentPage;
                if (hover || active) DrawRectangleRec(area, bgCardHover);
                const char *label = locked ? "CÀI ĐẶT (KHÓA)" : item.label;
                int fontSize = 20;
                while (fontSize > 14 && MeasureTextEx(modernFont, label, fontSize, 1).x > 185)
                    --fontSize;
                VeChu(label, 35, menuY + (48 - fontSize) / 2, fontSize,
                      locked ? textGray : (active ? neonBlue : textWhite));
                if (hover && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) currentPage = item.page;
                menuY += 60;
            }
            static Page previous = DASHBOARD;
            if (previous != currentPage) {
                ++pageVersion;
                previous = currentPage;
            }
            VeChu("Welcome back", 280, 25, 30, textWhite);
            DrawRectangleRounded({1010, 25, 150, 50}, 0.5f, 10, bgSidebar);
            DrawCircle(1035, 50, 15, neonGreen);
            VeChu(CurrentUsername().c_str(), 1065, 38, 20, textWhite);

            // GỌI CÁC TRANG
            if (currentPage == DASHBOARD) {
                DrawDashboard(app);
            } else if (currentPage == MEMBERS) {
                DrawMembersPage(app);
            } else if (currentPage == PT_PAGE) {
                DrawPTPage(app);
            } else if (currentPage == SCHEDULE) {
                DrawSchedulePage(app);
            } else if (currentPage == EQUIPMENT) {
                DrawEquipmentPage(app);
            } else if (currentPage == PAYMENT) {
                DrawPaymentPage(app);
            } else if (currentPage == VISITS || (currentPage == HISTORY && IsAdmin())) {
                DrawVisits(app,currentPage==HISTORY);
            } else if (currentPage == SETTINGS && IsAdmin()) {
                DrawSettingsPage(app.accounts());
            } else {
                VeChu("Chức năng đang phát triển...", 280, 150, 24, textGray);
            }

            GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
            if (GuiButton({10, (float)virtualHeight - 60, 220, 40}, "ĐĂNG XUẤT")) {
                ++pageVersion;
                app.logout();
                currentPage = DASHBOARD;
            }
            GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
        }

        EndMode2D();
        EndDrawing();
    }

    loginPage.Unload();
    UnloadFont(modernFont);
    CloseWindow();
    return 0;
}
int main() {
    try {
        if (!DirectoryExists("data"))
            ChangeDirectory(GetApplicationDirectory());
        return runApp();
    } catch (const std::exception &e) {
        std::cerr << e.what() << std::endl;
        if (!IsWindowReady())
            InitWindow(920, 250, "Paradise Gym");
        SetTargetFPS(30);
        while (!WindowShouldClose()) {
            BeginDrawing();
            ClearBackground(bgMain);
            DrawText("Paradise Gym | Loi du lieu. Da dung de bao ve file.", 25, 35, 23, RED);
            DrawText(e.what(), 25, 85, 17, WHITE);
            DrawText("Kiem tra thu muc data va quyen ghi truoc khi mo lai.", 25, 135, 18, WHITE);
            EndDrawing();
        }
        CloseWindow();
        return 1;
    }
}
