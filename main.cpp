#include "raylib.h"
#include <algorithm> 
#include <fstream>   // Thư viện đọc/ghi file
#include <sstream>   // Thư viện xử lý chuỗi
#include <stdexcept> // Thư viện xử lý ngoại lệ Exception

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

// =========================================================
// NHÚNG CÁC MODULE 
// =========================================================
#include "Theme.h"
#include "Member.h"  
#include "FileLoader.h"

#include "Dashboard.h"
#include "MembersPage.h"
#include "PTPage.h"          // Trang PT mới
#include "SchedulePage.h"
#include "EquipmentPage.h"
#include "PaymentPage.h"
#include "SettingsPage.h"
#include "AccountManager.h"
#include "LoginPage.h"

using namespace std;

// Biến toàn cục
Account* currentUser = nullptr;
Font modernFont;

// ==========================================
// HÀM MAIN CHÍNH
// ==========================================
int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1200, 800, "Paradise Gym - Modern Dark Fitness");
    SetWindowMinSize(1200, 800);
    SetTargetFPS(60);

    AccountManager accountManager;
    accountManager.loadFromFile();

    LoginPage loginPage;

    const int virtualWidth = 1200;
    const int virtualHeight = 800;
    RenderTexture2D target = LoadRenderTexture(virtualWidth, virtualHeight);

    const char* vnChars = "aáàảãạăắằẳẵặâấầẩẫậeéèẻẽẹêếềểễệiíìỉĩịoóòỏõọôốồổỗộơớờởỡợuúùủũụưứừửữựyýỳỷỹỵđAÁÀẢÃẠĂẮẰẲẴẶÂẤẦẨẪẬEÉÈẺẼẸÊẾỀỂỄỆIÍÌỈĨỊOÓÒỎÕỌÔỐỒỔỖỘƠỚỜỞỠỢUÚÙỦŨỤƯỨỪỬỮỰYÝỲỶỸỴĐ 0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()-=_+[]{}|;':\",./<>?`~";
    int codepointCount = 0;
    int* codepoints = LoadCodepoints(vnChars, &codepointCount);
    modernFont = LoadFontEx("C:/Windows/Fonts/segoeuib.ttf", 72, codepoints, codepointCount);
    UnloadCodepoints(codepoints);
    SetTextureFilter(modernFont.texture, TEXTURE_FILTER_BILINEAR);

    GuiSetFont(modernFont);
    GuiSetStyle(DEFAULT, TEXT_SIZE, 20);
    GuiSetStyle(BUTTON, BORDER_WIDTH, 0);
    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
    GuiSetStyle(BUTTON, BASE_COLOR_FOCUSED, ColorToInt(bgCardHover));
    GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);

    Page currentPage = DASHBOARD; 
    
    // Khởi tạo các mảng động
    GymList<Member> memberList; LoadMembers(memberList);
    GymList<PersonalTrainer> ptList; LoadPT(ptList); // Load PT
    GymList<GymClass> scheduleList; LoadSchedule(scheduleList);
    GymList<Equipment> eqList; LoadEquipment(eqList);
    GymList<PaymentRecord> payList; LoadPayments(payList);
   
    auto VeChu = [&](const char* text, float x, float y, float size, Color color) {
        DrawTextEx(modernFont, text, {x, y}, size, 1, color);
    };

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_F11)) ToggleFullscreen(); 

        float scale = std::min((float)GetScreenWidth() / virtualWidth, (float)GetScreenHeight() / virtualHeight);
        SetMouseOffset(-(GetScreenWidth() - (virtualWidth * scale)) * 0.5f, -(GetScreenHeight() - (virtualHeight * scale)) * 0.5f);
        SetMouseScale(1.0f / scale, 1.0f / scale);

        BeginTextureMode(target);
        ClearBackground(bgMain);

        if (currentUser == nullptr) {
            currentUser = loginPage.Draw(accountManager);
        } 
        else {
            DrawRectangle(0, 0, 240, virtualHeight, bgSidebar);
            VeChu("PARADISE GYM", 20, 30, 24, neonGreen);
            
            // Căn chỉnh lại tọa độ Y của các nút Sidebar
            if (GuiButton({ 10, 100, 220, 50 }, "     DASHBOARD")) currentPage = DASHBOARD;
            if (GuiButton({ 10, 160, 220, 50 }, "     MEMBERS"))   currentPage = MEMBERS;
            if (GuiButton({ 10, 220, 220, 50 }, "     TRAINERS"))  currentPage = PT_PAGE;
            if (GuiButton({ 10, 280, 220, 50 }, "     SCHEDULE"))  currentPage = SCHEDULE;
            if (GuiButton({ 10, 340, 220, 50 }, "     EQUIPMENT")) currentPage = EQUIPMENT;
            if (GuiButton({ 10, 400, 220, 50 }, "     PAYMENT"))   currentPage = PAYMENT;
            
            if (currentUser->isAdmin()) {
                if (GuiButton({ 10, 460, 220, 50 }, "     SETTINGS")) currentPage = SETTINGS;
            } else {
                GuiDisable(); 
                GuiButton({ 10, 460, 220, 50 }, "     SETTINGS (LOCKED)");
                GuiEnable();  
            }

            VeChu("Welcome back", 280, 25, 30, textWhite);
            DrawRectangleRounded({ 1010, 25, 150, 50 }, 0.5f, 10, bgSidebar);
            DrawCircle(1035, 50, 15, neonGreen);
            VeChu(currentUser->getUsername().c_str(), 1065, 38, 20, textWhite);

            // GỌI CÁC TRANG
            if (currentPage == DASHBOARD) {
                DrawDashboard(memberList, scheduleList, eqList, payList);
            } else if (currentPage == MEMBERS) {
               DrawMembersPage(memberList, payList);
            } else if (currentPage == PT_PAGE) {
               DrawPTPage(ptList); 
            } else if (currentPage == SCHEDULE) {
                DrawSchedulePage(scheduleList, ptList);
            } else if (currentPage == EQUIPMENT) {
                DrawEquipmentPage(eqList);
            } else if (currentPage == PAYMENT) {
                DrawPaymentPage(payList, memberList);
            } else if (currentPage == SETTINGS) {
                DrawSettingsPage(accountManager);
            } else {
                VeChu("Chức năng đang phát triển...", 280, 150, 24, textGray);
            }

            GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
            if (GuiButton({ 10, (float)virtualHeight - 60, 220, 40 }, "LOG OUT")) {
                currentUser = nullptr; 
                currentPage = DASHBOARD; 
            }
            GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT); 
        }

        EndTextureMode(); 

        BeginDrawing();
        ClearBackground({ 10, 15, 25, 255 }); 
        DrawTexturePro(target.texture, 
            { 0.0f, 0.0f, (float)target.texture.width, (float)-target.texture.height },
            { (GetScreenWidth() - ((float)virtualWidth * scale)) * 0.5f, 
              (GetScreenHeight() - ((float)virtualHeight * scale)) * 0.5f,
              (float)virtualWidth * scale, (float)virtualHeight * scale },
            { 0, 0 }, 0.0f, WHITE);
        EndDrawing();
    }
    
    UnloadRenderTexture(target);
    UnloadFont(modernFont);
    CloseWindow();
    return 0;
}