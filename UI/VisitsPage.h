#pragma once
#include "../BLL/GymApp.h"
#include "Theme.h"
#include "raygui.h"
#include "../algorithm/DateCalculation.h"
#include <algorithm>

inline void DrawVisits(GymApp &app,bool history) {
    static unsigned long long version=0;
    static char id[32]={};
    static string message;
    static vector<string> log;
    static int offset=0;
    static bool success=false;
    if (version!=pageVersion) {
        version=pageVersion;
        message.clear();
        id[0]=0;
        offset=0;
        log.clear();
        if (history) log=app.history();
    }
    VeChu(history ? "NHẬT KÝ THAO TÁC" : "KIỂM SOÁT RA VÀO",280,100,30,textWhite);
    const GymList<Visit> &visits=app.getVisits();
    GuiSetStyle(BUTTON,TEXT_ALIGNMENT,TEXT_ALIGN_CENTER);
    if (!history) {
        VeChu("Mã hội viên",285,166,18,textGray);
        GuiSetStyle(TEXTBOX,TEXT_ALIGNMENT,TEXT_ALIGN_LEFT);
        GuiTextBox({410,151,205,45},id,sizeof(id),true);
        GuiSetStyle(BUTTON,BASE_COLOR_NORMAL,ColorToInt({20,83,45,255}));
        bool enter=GuiButton({640,151,145,45},"CHECK-IN");
        GuiSetStyle(BUTTON,BASE_COLOR_NORMAL,ColorToInt({7,89,133,255}));
        bool leave=GuiButton({800,151,145,45},"CHECK-OUT");
        if (enter || leave) {
            string code=id;
            for (char &c:code) if(c>='a' && c<='z') c-=32;
            ServiceResult result=app.RecordVisit(code,enter);
            message=result.message;
            success=result.success;
            if(success) { id[0]=0; offset=0; }
        }
        VeChu(TextFormat("Trong phòng: %d",app.insideCount()),960,165,18,neonGreen);
        VeChu(message.c_str(),285,212,18,success ? neonGreen : neonOrange);
    } else {
        VeChu("Thời gian   |   Tài khoản   |   Thao tác",280,172,19,textGray);
    }
    GuiSetStyle(BUTTON,BASE_COLOR_NORMAL,ColorToInt(bgSidebar));
    int size=history ? (int)log.size() : visits.size();
    offset=std::max(0,std::min(std::max(0,size-10),offset-(int)GetMouseWheelMove()*2));
    DrawRectangleRounded({280,250,870,500},0.04f,10,bgCard);
    VeChu(history ? "GẦN NHẤT" : "MÃ HV",304,268,16,neonBlue);
    if (!history) {
        VeChu("VÀO",475,268,16,neonBlue);
        VeChu("RA",820,268,16,neonBlue);
    }
    if (!size) VeChu("Chưa có dữ liệu",304,325,18,textGray);
    for(int row=0;row<10 && row+offset<size;row++) {
        int i=size-1-row-offset, y=310+row*43;
        DrawLine(295,y-10,1135,y-10,bgCardHover);
        if(history) {
            int font=17;
            while(font>11 && MeasureTextEx(modernFont,log[i].c_str(),font,1).x>820) font--;
            VeChu(log[i].c_str(),304,y,font,textWhite);
        } else {
            const Visit &v=visits[i];
            VeChu(v.memberId.c_str(),304,y,18,textWhite);
            VeChu(v.arrival.c_str(),475,y,18,textWhite);
            VeChu(v.open() ? "Đang tập" : v.departure.c_str(),820,y,18,v.open()?neonGreen:textGray);
        }
    }
    VeChu(TextFormat("%d / %d",std::min(offset+10,size),size),1040,267,15,textGray);
}
