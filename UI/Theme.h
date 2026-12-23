#pragma once
#include "raylib.h"

// 1. Khai báo danh sách các trang (Đã bổ sung PT_PAGE khớp với main.cpp)
enum Page { DASHBOARD, MEMBERS, PT_PAGE, SCHEDULE, EQUIPMENT, PAYMENT, SETTINGS, VISITS, HISTORY };

// 2. Bộ mã màu Dark Fitness dùng chung toàn dự án
const Color bgMain = {15, 23, 42, 255};
const Color bgSidebar = {30, 41, 59, 255};
const Color bgCard = {30, 41, 59, 255};
const Color bgCardHover = {51, 65, 85, 255};
const Color textWhite = {248, 250, 252, 255};
const Color textGray = {148, 163, 184, 255};
const Color neonGreen = {34, 197, 94, 255};
const Color neonOrange = {249, 115, 22, 255};
const Color neonRed = {239, 68, 68, 255};
const Color neonBlue = {56, 189, 248, 255};

// 3. Biến Font chữ dùng chung
extern Font modernFont;
inline void VeChu(const char *text, float x, float y, float size, Color color) {
    DrawTextEx(modernFont, text, {x, y}, size, 1, color);
}
inline unsigned long long pageVersion = 1;

#include <cmath>

// Raylib cắt vùng cuộn theo pixel màn hình, độc lập với camera.
inline Camera2D uiCamera = {{0, 0}, {0, 0}, 0, 1};
inline void BeginUiClip(Rectangle area) {
    float scale = uiCamera.zoom;
    int x = (int)std::round(area.x * scale);
    int y = (int)std::round(area.y * scale);
    int right = (int)std::round((area.x + area.width) * scale);
    int bottom = (int)std::round((area.y + area.height) * scale);
    BeginScissorMode((int)uiCamera.offset.x + x, (int)uiCamera.offset.y + y, right - x, bottom - y);
}
