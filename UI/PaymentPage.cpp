#include "../algorithm/StringParsing.h"
#include "../BLL/AccountManager.h"
#include "../BLL/ServiceResult.h"
#include <algorithm>
#include "PaymentPage.h"
#include "../BLL/PaymentService.h"
#include "Theme.h"
#include "raygui.h"
#include <string>
#include <cstring>

namespace {
struct PaymentState {
    string notice;
    int noticeTime = 0;
    GymList<int> filteredIndices;
    string cacheKey;
    char searchBoxPay[64] = "";
    bool searchEditModePay = false;
    int selectedPayIndex = -1;
    bool showPayModal = false;
    bool showPayDetailModal = false;
    int detailPayIndex = -1;
    bool showStatsModal = false;

    float scrollOffsetPay = 0;
    bool cancelling = false;
    char reason[49] = "";

    void drawStats(const GymList<PaymentRecord> &payList) {
        if (showStatsModal && IsAdmin()) {
            DrawRectangle(0, 0, 1200, 800, {0, 0, 0, 170});
            Rectangle statsRec = {350, 150, 500, 480};
            DrawRectangleRounded(statsRec, 0.05f, 10, bgMain);
            DrawRectangleRoundedLines(statsRec, 0.05f, 10, neonOrange);
            VeChu("BÁO CÁO DOANH THU", statsRec.x + 130, statsRec.y + 25, 24, neonOrange);
            DrawLine(statsRec.x + 30, statsRec.y + 60, statsRec.x + statsRec.width - 30, statsRec.y + 60,
                     {51, 65, 85, 255});

            RevenueStats stats = PaymentService::GetRevenueStats(payList);
            float sLblX = statsRec.x + 40, sValX = statsRec.x + 280, sY = statsRec.y + 90, sSpc = 55.0f;

            VeChu("Doanh thu Hôm nay:", sLblX, sY, 20, textGray);
            VeChu(FormatCurrencyAlgo(stats.revToday).c_str(), sValX, sY, 22, textWhite);
            sY += sSpc;
            VeChu("Doanh thu Tháng này:", sLblX, sY, 20, textGray);
            VeChu(FormatCurrencyAlgo(stats.revMonth).c_str(), sValX, sY, 22, textWhite);
            sY += sSpc;
            VeChu("Doanh thu Năm nay:", sLblX, sY, 20, textGray);
            VeChu(FormatCurrencyAlgo(stats.revYear).c_str(), sValX, sY, 22, textWhite);
            sY += sSpc;

            DrawLine(statsRec.x + 40, sY - 10, statsRec.x + statsRec.width - 40, sY - 10,
                     {51, 65, 85, 255});
            VeChu("TỔNG DOANH THU:", sLblX, sY + 10, 22, neonGreen);
            VeChu(FormatCurrencyAlgo(stats.revTotal).c_str(), sValX - 20, sY + 10, 26, neonGreen);

            GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({51, 65, 85, 255}));
            if (GuiButton({statsRec.x + 185, statsRec.y + 400, 130, 45}, "ĐÓNG"))
                showStatsModal = false;
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
        }
    }
    void drawDetails(const GymList<PaymentRecord> &payList) {
        if (showPayDetailModal && detailPayIndex >= 0 && detailPayIndex < payList.size()) {
            const PaymentRecord &p = payList[detailPayIndex];
            std::string planName = p.getPlan();

            DrawRectangle(0, 0, 1200, 800, {0, 0, 0, 170});
            Rectangle popupRec = {380, 150, 470, 460};
            DrawRectangleRounded(popupRec, 0.05f, 10, bgMain);
            DrawRectangleRoundedLines(popupRec, 0.05f, 10, neonGreen);
            VeChu("CHI TIẾT HÓA ĐƠN", popupRec.x + 130, popupRec.y + 25, 22, neonGreen);
            DrawLine(popupRec.x + 30, popupRec.y + 60, popupRec.x + popupRec.width - 30, popupRec.y + 60,
                     {51, 65, 85, 255});

            float lblX = popupRec.x + 40, valX = popupRec.x + 200, currY = popupRec.y + 80,
                  lineSpacing = 45.0f;
            VeChu("Mã Giao Dịch:", lblX, currY, 18, textGray);
            VeChu(p.getPaymentId().c_str(), valX, currY, 18, textWhite);
            currY += lineSpacing;
            VeChu("Tên Hội Viên:", lblX, currY, 18, textGray);
            VeChu((p.getMemberId() + " - " + p.getMemberName()).c_str(), valX, currY, 18, textWhite);
            currY += lineSpacing;
            VeChu("Gói đăng ký:", lblX, currY, 18, textGray);
            VeChu(planName.c_str(), valX, currY, 18, neonBlue);
            currY += lineSpacing;
            VeChu("Số tiền:", lblX, currY, 18, textGray);
            VeChu(FormatCurrencyAlgo(p.getAmount()).c_str(), valX, currY, 20, neonOrange);
            currY += lineSpacing;
            VeChu("Ngày GD:", lblX, currY, 18, textGray);
            VeChu(p.getDate().c_str(), valX, currY, 18, textWhite);
            currY += lineSpacing;

            VeChu("Trạng thái:", lblX, currY, 18, textGray);
            bool isPaid = p.paid();
            VeChu(p.cancelled() ? "Đã hủy" : isPaid ? "Đã thanh toán" : "Chờ thanh toán", valX, currY, 18,
                  isPaid ? neonGreen : neonRed);
            if (p.cancelled()) VeChu(("Hủy: "+p.cancelReason()).c_str(),420,503,15,neonOrange);
            if (p.startDate()!="-")
                VeChu(("Kỳ tập: "+p.startDate()+" - "+p.endDate()).c_str(),420,476,16,neonBlue);

            GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({51, 65, 85, 255}));
            if (GuiButton({popupRec.x + 170, popupRec.y + 390, 130, 42}, "ĐÓNG"))
                showPayDetailModal = false;
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
        }
    }
    void drawForm(GymApp &app) {
        if (!showPayModal) return;
        const PaymentRecord &p=app.getPayments()[selectedPayIndex];
        DrawRectangle(0,0,1200,800,{0,0,0,170});
        DrawRectangleRounded({360,200,540,385},0.06f,10,bgCard);
        VeChu(cancelling ? "HỦY GIAO DỊCH" : "XÁC NHẬN ĐÃ NHẬN TIỀN",400,235,24,neonGreen);
        VeChu((p.getId()+"    "+p.getMemberId()+"    "+p.getMemberName()).c_str(),400,288,18,textWhite);
        VeChu(p.getPlan().c_str(),400,330,20,neonBlue);
        VeChu(FormatCurrencyAlgo(p.getAmount()).c_str(),400,370,24,neonOrange);
        if (cancelling) {
            VeChu("Lý do hủy",400,427,17,textGray);
            GuiTextBox({500,415,350,40},reason,sizeof(reason),true);
        } else VeChu("Chỉ xác nhận sau khi đã thu đủ tiền.",400,425,17,textGray);
        GuiSetStyle(BUTTON,BASE_COLOR_NORMAL,ColorToInt(cancelling ? Color{127,29,29,255} : Color{20,83,45,255}));
        if (GuiButton({400,500,200,44},cancelling ? "HỦY GIAO DỊCH" : "ĐÃ THU ĐỦ")) {
            ServiceResult result=cancelling ? app.CancelPayment(selectedPayIndex,reason) :
                                             app.ConfirmPayment(selectedPayIndex);
            showPayModal=false;
            notice=result.message;
            noticeTime=280;
        }
        GuiSetStyle(BUTTON,BASE_COLOR_NORMAL,ColorToInt(bgSidebar));
        if (GuiButton({650,500,200,44},"QUAY LẠI")) showPayModal=false;
    }
    void DrawPaymentPage(GymApp &app) {
        const GymList<PaymentRecord> &payList = app.getPayments();
        VeChu("QUẢN LÝ THANH TOÁN", 280, 100, 32, textWhite);
        GuiSetStyle(TEXTBOX, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);

        bool blockUI = showPayModal || showPayDetailModal || showStatsModal;

        if (!blockUI && GuiTextBox({280, 150, 260, 40}, searchBoxPay, 64, searchEditModePay))
            searchEditModePay = !searchEditModePay;
        VeChu("Tìm mã GD, tên HV...", 290, 160, 16, searchBoxPay[0] == '\0' ? textGray : BLANK);

        if (IsAdmin()) {
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({14, 116, 144, 255}));
            if (GuiButton({560, 150, 140, 40}, "THỐNG KÊ") && !blockUI)
                showStatsModal = true;
        }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt({20, 83, 45, 255}));
        bool selected=selectedPayIndex>=0 && selectedPayIndex<payList.size();
        if (!blockUI && GuiButton({720,150,128,40},"THU TIỀN")) {
            if (selected && payList[selectedPayIndex].pending()) {
                showPayModal=true;
                cancelling=false;
            } else { notice="Chọn một hóa đơn chờ thanh toán."; noticeTime=200; }
        }
        GuiSetStyle(BUTTON,BASE_COLOR_NORMAL,ColorToInt(bgCardHover));
        if (!blockUI && GuiButton({860,150,120,40},"CHI TIẾT") && selected) {
            showPayDetailModal=true;
            detailPayIndex=selectedPayIndex;
        }
        GuiSetStyle(BUTTON,BASE_COLOR_NORMAL,ColorToInt({127,29,29,255}));
        if (IsAdmin() && !blockUI && GuiButton({992,150,155,40},"HỦY GIAO DỊCH")) {
            if (selected && !payList[selectedPayIndex].cancelled()) {
                showPayModal=true;
                cancelling=true;
                reason[0]=0;
            } else { notice="Chọn giao dịch chưa hủy."; noticeTime=200; }
        }
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, ColorToInt(bgSidebar));
        GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);

        DrawRectangleRounded({280, 210, 870, 550}, 0.05f, 10, bgCard);
        VeChu("MÃ GD", 300, 225, 16, textGray);
        VeChu("HỘI VIÊN", 430, 225, 16, textGray);
        VeChu("SỐ TIỀN", 650, 225, 16, textGray);
        VeChu("NGÀY GD", 820, 225, 16, textGray);
        VeChu("TRẠNG THÁI", 970, 225, 16, textGray);
        DrawLine(280, 255, 1150, 255, {81, 99, 122, 255});

        string filterKey = string(searchBoxPay) + ":" + to_string(DataRevision());
        if (cacheKey != filterKey) {
            cacheKey = filterKey;
            filteredIndices = PaymentService::SearchPayments(payList, std::string(searchBoxPay));
            std::reverse(filteredIndices.begin(),filteredIndices.end());
            scrollOffsetPay = 0;
            if (std::find(filteredIndices.begin(), filteredIndices.end(), selectedPayIndex) ==
                filteredIndices.end())
                selectedPayIndex = -1;
        }

        Rectangle listArea = {280, 256, 870, 504};
        float itemHeight = 55.0f;
        if (!blockUI && CheckCollisionPointRec(GetMousePosition(), listArea))
            scrollOffsetPay += GetMouseWheelMove() * 30.0f;
        float maxScroll = std::min(0.0f, listArea.height - filteredIndices.size() * itemHeight);
        scrollOffsetPay = std::max(maxScroll, std::min(0.0f, scrollOffsetPay));

        BeginUiClip(listArea);
        float startY = 275 + scrollOffsetPay;
        for (int i = 0; i < filteredIndices.size(); i++) {
            int actualIndex = filteredIndices[i];
            if (startY + 45 >= listArea.y && startY - 10 <= listArea.y + listArea.height) {
                Rectangle rowRect = {280, startY - 10, 870, 45};
                if (!blockUI && CheckCollisionPointRec(GetMousePosition(), rowRect) &&
                    IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                    selectedPayIndex = actualIndex;
                if (selectedPayIndex == actualIndex) {
                    DrawRectangleRec(rowRect, bgCardHover);
                    DrawRectangle(280, startY - 10, 4, 45, neonGreen);
                }

                VeChu(payList[actualIndex].getPaymentId().c_str(), 300, startY, 18, textWhite);
                VeChu(payList[actualIndex].getMemberName().c_str(), 430, startY, 18, textWhite);
                VeChu(FormatCurrencyAlgo(payList[actualIndex].getAmount()).c_str(), 650, startY, 18,
                      neonOrange);
                VeChu(payList[actualIndex].getDate().c_str(), 820, startY, 18, textWhite);

                bool isPaid = payList[actualIndex].paid();
                std::string stt = payList[actualIndex].cancelled() ? "Đã hủy" : isPaid ? "Thành công" : "Chưa thanh toán";
                Color badgeBg = payList[actualIndex].cancelled() ? bgCardHover : isPaid ? Color{20, 83, 45, 255} : Color{185, 28, 28, 255};
                Color badgeTextClr = isPaid ? neonGreen : Color{254, 202, 202, 255};

                Rectangle statusRec = {960, startY - 3, 140, 28};
                DrawRectangleRounded(statusRec, 0.4f, 8, badgeBg);
                Vector2 textSize = MeasureTextEx(modernFont, stt.c_str(), 14, 1);
                VeChu(stt.c_str(), statusRec.x + (statusRec.width - textSize.x) / 2.0f,
                      statusRec.y + (statusRec.height - textSize.y) / 2.0f, 14, badgeTextClr);

                Rectangle dotBtnRec = {1120, startY - 3, 20, 28};
                bool isDotHovered = !blockUI && CheckCollisionPointRec(GetMousePosition(), dotBtnRec);
                if (isDotHovered) {
                    DrawRectangleRounded(dotBtnRec, 0.3f, 6, bgCardHover);
                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                        detailPayIndex = actualIndex;
                        showPayDetailModal = true;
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

        // --- POPUP THỐNG KÊ DOANH THU ---
        drawStats(payList);

        // --- POPUP CHI TIẾT HÓA ĐƠN ---
        drawDetails(payList);

        // Thu tiền hoặc hủy giao dịch.
        drawForm(app);
        if (noticeTime > 0) {
            VeChu(notice.c_str(), 300, 775, 17, neonOrange);
            --noticeTime;
        }
    }
};
} // namespace
void DrawPaymentPage(GymApp &app) {
    static unsigned long long version = 0;
    static PaymentState state;
    if (version != pageVersion) {
        state = PaymentState{};
        version = pageVersion;
    }
    state.DrawPaymentPage(app);
}
