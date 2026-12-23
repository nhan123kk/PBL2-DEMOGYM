#include "LoginPage.h"
#include "raygui.h"
#include "Theme.h"
#include <cstring>
#include <string>

// Khai báo biến font toàn cục từ main.cpp sang để dùng
extern Font modernFont;

static Texture2D landingTexture = {0};
static bool isLandingTextureLoaded = false;
static bool showLoginForm = false; // false: Màn hình chờ | true: Màn hình đăng nhập
static bool showPassword = false;  // Cờ bật/tắt hiển thị mật khẩu

// Tự động tìm và tải ảnh nền 1 lần duy nhất
static void LoadLandingImageIfNeeded() {
    if (isLandingTextureLoaded)
        return;

    std::string appDir = GetApplicationDirectory();
    const char *fileNames[] = {"landing_bg.png",
                               "landing_bg.png.png",
                               "resources/landing_bg.png",
                               "resources/landing_bg.png.png",
                               "Gemini_Generated_Image_i9lxm4i9lxm4i9lx.png",
                               "resources/Gemini_Generated_Image_i9lxm4i9lxm4i9lx.png"};

    for (const char *name : fileNames) {
        std::string fullPath = appDir + std::string(name);
        if (FileExists(name)) {
            landingTexture = LoadTexture(name);
            SetTextureFilter(landingTexture, TEXTURE_FILTER_BILINEAR);
            break;
        } else if (FileExists(fullPath.c_str())) {
            landingTexture = LoadTexture(fullPath.c_str());
            SetTextureFilter(landingTexture, TEXTURE_FILTER_BILINEAR);
            break;
        }
    }
    isLandingTextureLoaded = true;
}

// Vẽ ảnh theo chuẩn "Cover / Center-Crop" -> Không bao giờ bị bóp méo tỉ lệ ảnh
static void DrawTextureCover(Texture2D tex, Rectangle destRec, Color tint) {
    if (tex.id <= 0)
        return;
    float texAspect = (float)tex.width / (float)tex.height;
    float destAspect = destRec.width / destRec.height;

    Rectangle srcRec = {0, 0, (float)tex.width, (float)tex.height};
    if (texAspect > destAspect) {
        // Ảnh rộng hơn khung -> Cắt bớt 2 bên lề trái/phải để giữ chuẩn tỉ lệ giữa
        srcRec.width = (float)tex.height * destAspect;
        srcRec.x = ((float)tex.width - srcRec.width) / 2.0f;
    } else {
        // Ảnh cao hơn khung -> Cắt bớt trên/dưới
        srcRec.height = (float)tex.width / destAspect;
        srcRec.y = ((float)tex.height - srcRec.height) / 2.0f;
    }
    DrawTexturePro(tex, srcRec, destRec, {0, 0}, 0.0f, tint);
}

// Hàm vẽ nút bấm bo tròn hiện đại có hiệu ứng Hover
static bool DrawModernButton(Rectangle bounds, const char *text, float roundness, Color baseBg,
                             Color hoverBg, Color borderCol, Color textCol, int fontSize = 20) {
    Vector2 mouse = GetMousePosition();
    bool isHover = CheckCollisionPointRec(mouse, bounds);
    Color currentBg = isHover ? hoverBg : baseBg;

    DrawRectangleRounded(bounds, roundness, 16, currentBg);
    if (borderCol.a > 0) {
        DrawRectangleRoundedLines(bounds, roundness, 16, borderCol);
    }

    Vector2 textSize = MeasureTextEx(modernFont, text, (float)fontSize, 1);
    float textX = bounds.x + (bounds.width - textSize.x) / 2.0f;
    float textY = bounds.y + (bounds.height - textSize.y) / 2.0f;
    DrawTextEx(modernFont, text, {textX, textY}, (float)fontSize, 1, textCol);

    return (isHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON));
}

// Xử lý gõ bàn phím mượt mà cho ô Input tự thiết kế
static void HandleCustomTextInput(char *buffer, int maxLen) {
    int key = GetCharPressed();
    while (key > 0) {
        if (key >= 32 && key <= 126) {
            int len = (int)strlen(buffer);
            if (len < maxLen - 1) {
                buffer[len] = (char)key;
                buffer[len + 1] = '\0';
            }
        }
        key = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
        int len = (int)strlen(buffer);
        if (len > 0)
            buffer[len - 1] = '\0';
    }
}

LoginPage::LoginPage() {
    memset(usernameInput, 0, 64);
    memset(passwordInput, 0, 64);
    usernameEditMode = true; // Tự động focus vào ô Tài khoản khi mở form
    passwordEditMode = false;
    loginFailed = false;
}

void LoginPage::Draw(AccountManager &accountManager) {

    int virtualWidth = 1200;
    int virtualHeight = 800;

    LoadLandingImageIfNeeded();
    Vector2 mouse = GetMousePosition();

    // =========================================================================
    // MÀN HÌNH 1: LANDING SCREEN (ẢNH TOÀN MÀN HÌNH + THANH HEADER TRÊN CÙNG)
    // =========================================================================
    if (!showLoginForm) {
        if (landingTexture.id > 0) {
            DrawTextureCover(landingTexture, {0, 0, (float)virtualWidth, (float)virtualHeight}, WHITE);
        } else {
            DrawRectangleGradientV(0, 0, virtualWidth, virtualHeight, bgMain, bgSidebar);
            for (int i = 0; i < 7; ++i)
                DrawCircleLines(1110, 610, 140 + i * 48, ColorAlpha(neonGreen, 0.2f));
            VeChu("PARADISE", 100, 275, 92, textWhite);
            VeChu("GYM", 100, 370, 92, neonGreen);
            VeChu("QUẢN LÝ PHÒNG TẬP", 106, 500, 23, textGray);
        }

        // Thanh Top Bar bán trong suốt giúp nút "Đăng nhập" cực kỳ nổi bật và sang trọng
        DrawRectangleGradientV(0, 0, virtualWidth, 110, Color{8, 12, 22, 210}, Color{8, 12, 22, 0});

        // Logo góc trái trên
        DrawCircle(48, 48, 6, neonGreen);
        DrawTextEx(modernFont, "PARADISE GYM", {65, 34}, 26, 1, textWhite);
        DrawTextEx(modernFont, "FITNESS & YOGA CENTER", {255, 40}, 15, 1, neonGreen);

        // Nút "Đăng nhập" bo tròn góc phải trên
        Rectangle loginPillBtn = {(float)virtualWidth - 195.0f, 26.0f, 160.0f, 46.0f};
        if (DrawModernButton(loginPillBtn, "Đăng nhập  >", 0.85f,
                             Color{34, 197, 94, 220}, // Xanh lá neon nổi bật
                             Color{22, 163, 74, 255}, // Đậm hơn khi di chuột
                             textWhite, textWhite, 19)) {
            showLoginForm = true;
            loginFailed = false;
            usernameEditMode = true;
            passwordEditMode = false;
        }

        return;
    }

    // =========================================================================
    // MÀN HÌNH 2: FLOATING SPLIT CARD (KHUNG ĐĂNG NHẬP ĐÔI NỔI GIỮA MÀN HÌNH)
    // =========================================================================

    // 1. Vẽ ảnh nền phía sau được làm tối mờ (Backdrop)
    if (landingTexture.id > 0) {
        DrawTextureCover(landingTexture, {0, 0, (float)virtualWidth, (float)virtualHeight},
                         Color{90, 100, 115, 255});
    }
    DrawRectangle(0, 0, virtualWidth, virtualHeight, Color{10, 15, 28, 220});

    // 2. Kích thước Khung Card Trung Tâm (920 x 540)
    float cardW = 920.0f;
    float cardH = 540.0f;
    float cardX = (virtualWidth - cardW) / 2.0f;  // 140
    float cardY = (virtualHeight - cardH) / 2.0f; // 130
    float leftPanelW = 430.0f;                    // Nửa trái chứa Poster
    float rightPanelW = cardW - leftPanelW;       // 490 (Nửa phải chứa Form)

    // Đổ bóng (Drop Shadow) phía dưới Card tạo chiều sâu 3D
    DrawRectangleRounded({cardX - 8, cardY + 10, cardW + 16, cardH + 16}, 0.05f, 16,
                         Color{0, 0, 0, 140});

    // Nền chính của Card
    Rectangle cardRect = {cardX, cardY, cardW, cardH};
    DrawRectangleRounded(cardRect, 0.04f, 16, Color{18, 26, 44, 255});

    // -------------------------------------------------------------------------
    // 3. NỬA TRÁI CỦA CARD: POSTER ẢNH (CẮT TỈ LỆ CHUẨN - KHÔNG BỊ MÉO)
    // -------------------------------------------------------------------------
    Rectangle leftRect = {cardX, cardY, leftPanelW, cardH};
    BeginUiClip(leftRect);
    if (landingTexture.id > 0) {
        // Dùng hàm Center-Crop để ảnh luôn giữ chuẩn tỉ lệ, không bị bóp ngang
        DrawTextureCover(landingTexture, leftRect, WHITE);
    } else {
        DrawRectangleRec(leftRect, Color{20, 45, 40, 255});
    }

    // Phủ lớp Gradient hòa mượt từ ảnh bên trái sang nền tối của form bên phải
    DrawRectangleGradientH((int)(leftRect.x + leftRect.width - 110), (int)leftRect.y, 110,
                           (int)leftRect.height, Color{18, 26, 44, 0}, Color{18, 26, 44, 255});
    // Phủ lớp Gradient tối ở đáy poster để làm nổi chữ Slogan
    DrawRectangleGradientV((int)leftRect.x, (int)(leftRect.y + leftRect.height - 170),
                           (int)leftRect.width, 170, Color{10, 15, 28, 0}, Color{10, 15, 28, 235});

    // Badge thương hiệu ở góc dưới bên trái Poster
    DrawRectangleRounded({leftRect.x + 28, leftRect.y + leftRect.height - 115, 85, 24}, 0.5f, 8,
                         neonGreen);
    DrawTextEx(modernFont, "PRO GYM", {leftRect.x + 41, leftRect.y + leftRect.height - 111}, 14, 1,
               bgMain);
    DrawTextEx(modernFont, "HỆ THỐNG QUẢN LÝ PHÒNG TẬP",
               {leftRect.x + 28, leftRect.y + leftRect.height - 82}, 20, 1, textWhite);
    DrawTextEx(modernFont, "Hiện đại - Chuyên nghiệp - Đồng bộ thời gian thực",
               {leftRect.x + 28, leftRect.y + leftRect.height - 54}, 15, 1, textGray);
    EndScissorMode();

    // Viền bo quanh toàn bộ Card
    DrawRectangleRoundedLines(cardRect, 0.04f, 16, Color{56, 189, 248, 70});

    // -------------------------------------------------------------------------
    // 4. NỬA PHẢI CỦA CARD: FORM ĐĂNG NHẬP HIỆN ĐẠI
    // -------------------------------------------------------------------------
    float formX = cardX + leftPanelW + 45.0f; // Lề trái của Form
    float formW = rightPanelW - 90.0f;        // Độ rộng các ô Input (400px)
    float formY = cardY + 48.0f;

    // Tiêu đề Form
    DrawTextEx(modernFont, "CHÀO MỪNG TRỞ LẠI", {formX, formY}, 15, 1, neonGreen);
    DrawTextEx(modernFont, "ĐĂNG NHẬP HỆ THỐNG", {formX, formY + 24}, 30, 1, textWhite);
    DrawRectangle((int)formX, (int)(formY + 64), 55, 4, neonGreen); // Thanh gạch chân tạo điểm nhấn

    // Xử lý phím TAB để chuyển nhanh giữa 2 ô nhập
    if (IsKeyPressed(KEY_TAB)) {
        usernameEditMode = !usernameEditMode;
        passwordEditMode = !usernameEditMode;
    }

    // --- Ô NHẬP 1: TÊN ĐĂNG NHẬP ---
    DrawTextEx(modernFont, "Tên đăng nhập", {formX, formY + 92}, 17, 1, textGray);
    Rectangle userBox = {formX, formY + 118, formW, 50};
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        if (CheckCollisionPointRec(mouse, userBox)) {
            usernameEditMode = true;
            passwordEditMode = false;
        }
    }
    if (usernameEditMode)
        HandleCustomTextInput(usernameInput, 64);

    // Vẽ ô Username bo góc + Badge "USER"
    DrawRectangleRounded(userBox, 0.25f, 12,
                         usernameEditMode ? Color{30, 41, 59, 255} : Color{12, 18, 32, 255});
    DrawRectangleRoundedLines(userBox, 0.25f, 12, usernameEditMode ? neonGreen : Color{51, 65, 85, 255});
    DrawRectangleRounded({userBox.x + 10, userBox.y + 11, 54, 28}, 0.3f, 8,
                         usernameEditMode ? ColorAlpha(neonGreen, 0.2f) : bgSidebar);
    DrawTextEx(modernFont, "USER", {userBox.x + 20, userBox.y + 17}, 14, 1,
               usernameEditMode ? neonGreen : textGray);

    if (strlen(usernameInput) == 0 && !usernameEditMode) {
        DrawTextEx(modernFont, "Nhập tài khoản (VD: admin)...", {userBox.x + 76, userBox.y + 16}, 17, 1,
                   Color{100, 116, 139, 255});
    } else {
        std::string dispUser = std::string(usernameInput) +
                               (usernameEditMode && ((int)(GetTime() * 2) % 2 == 0) ? "|" : "");
        DrawTextEx(modernFont, dispUser.c_str(), {userBox.x + 76, userBox.y + 15}, 19, 1, textWhite);
    }

    // --- Ô NHẬP 2: MẬT KHẨU (CÓ CHE DẤU * VÀ NÚT HIỆN/ẨN) ---
    DrawTextEx(modernFont, "Mật khẩu", {formX, formY + 188}, 17, 1, textGray);
    Rectangle passBox = {formX, formY + 214, formW, 50};
    Rectangle togglePassBtn = {passBox.x + passBox.width - 62, passBox.y + 11, 52, 28};

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        if (CheckCollisionPointRec(mouse, togglePassBtn)) {
            showPassword = !showPassword;
        } else if (CheckCollisionPointRec(mouse, passBox)) {
            passwordEditMode = true;
            usernameEditMode = false;
        }
    }
    if (passwordEditMode)
        HandleCustomTextInput(passwordInput, 64);

    // Vẽ ô Password bo góc + Badge "PASS"
    DrawRectangleRounded(passBox, 0.25f, 12,
                         passwordEditMode ? Color{30, 41, 59, 255} : Color{12, 18, 32, 255});
    DrawRectangleRoundedLines(passBox, 0.25f, 12, passwordEditMode ? neonGreen : Color{51, 65, 85, 255});
    DrawRectangleRounded({passBox.x + 10, passBox.y + 11, 54, 28}, 0.3f, 8,
                         passwordEditMode ? ColorAlpha(neonGreen, 0.2f) : bgSidebar);
    DrawTextEx(modernFont, "PASS", {passBox.x + 20, passBox.y + 17}, 14, 1,
               passwordEditMode ? neonGreen : textGray);

    if (strlen(passwordInput) == 0 && !passwordEditMode) {
        DrawTextEx(modernFont, "Nhập mật khẩu...", {passBox.x + 76, passBox.y + 16}, 17, 1,
                   Color{100, 116, 139, 255});
    } else {
        std::string maskedPass =
            showPassword ? std::string(passwordInput) : std::string(strlen(passwordInput), '*');
        if (passwordEditMode && ((int)(GetTime() * 2) % 2 == 0))
            maskedPass += "|";
        DrawTextEx(modernFont, maskedPass.c_str(), {passBox.x + 76, passBox.y + 15}, 19, 1, textWhite);
    }

    // Nút nhỏ "HIỆN / ẨN" mật khẩu nằm gọn bên phải ô Password
    DrawRectangleRounded(togglePassBtn, 0.3f, 8,
                         CheckCollisionPointRec(mouse, togglePassBtn) ? bgCardHover : bgSidebar);
    DrawTextEx(modernFont, showPassword ? "ẨN" : "HIỆN",
               {togglePassBtn.x + (showPassword ? 16.0f : 10.0f), togglePassBtn.y + 6}, 14, 1, neonBlue);

    // --- THÔNG BÁO LỖI ĐĂNG NHẬP ---
    if (loginFailed) {
        DrawRectangleRounded({formX, formY + 276, formW, 32}, 0.25f, 8, Color{127, 29, 29, 120});
        DrawTextEx(modernFont, "! Sai tên đăng nhập hoặc mật khẩu, vui lòng thử lại.",
                   {formX + 12, formY + 284}, 15, 1, neonRed);
    }

    // --- NÚT BẤM "ĐĂNG NHẬP" CHÍNH ---
    Rectangle submitBtn = {formX, formY + 322, formW, 52};
    bool clickedLogin =
        DrawModernButton(submitBtn, "ĐĂNG NHẬP HỆ THỐNG", 0.3f,
                         Color{22, 163, 74, 255}, // Xanh lá đậm vừa phải để chữ trắng nổi bật
                         Color{34, 197, 94, 255}, // Sáng rực lên khi rê chuột vào
                         neonGreen, textWhite, 20);

    if (clickedLogin || IsKeyPressed(KEY_ENTER)) {
        std::string userStr(usernameInput);
        std::string passStr(passwordInput);

        bool loggedInUser = accountManager.login(userStr, passStr);

        if (!loggedInUser) {
            loginFailed = true;
        } else {
            loginFailed = false;
            showPassword = false;
            showLoginForm = false; // Khi Log Out sẽ trở về màn hình chờ
            memset(usernameInput, 0, 64);
            memset(passwordInput, 0, 64);
            usernameEditMode = true;
            passwordEditMode = false;
        }
    }

    // --- NÚT "< QUAY LẠI TRANG CHỦ" Ở DƯỚI CÙNG ---
    Rectangle backBtn = {formX + (formW - 210.0f) / 2.0f, formY + 392, 210.0f, 40.0f};
    if (DrawModernButton(backBtn, "< Quay lại màn hình chờ", 0.5f, Color{30, 41, 59, 180}, bgCardHover,
                         Color{71, 85, 105, 255}, textGray, 16)) {
        showPassword = false;
        memset(passwordInput, 0, 64);
        showLoginForm = false;
        loginFailed = false;
        return;
    }


}
void LoginPage::Unload() {
    if (landingTexture.id)
        UnloadTexture(landingTexture);
}
