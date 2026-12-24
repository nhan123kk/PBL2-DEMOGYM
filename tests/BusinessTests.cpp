#include "BLL/GymApp.h"
#include "BLL/DashboardService.h"
#include "BLL/MemberService.h"
#include "BLL/PaymentService.h"
#include "DAL/FileLoader.h"
#include <cassert>
#include <chrono>
namespace fs=std::filesystem;
int countPass=0;
#define CHECK(x) do { if(!(x)) throw runtime_error(string("Failed: ")+#x); countPass++; } while(false)
template<class F> bool blocked(F action) {
    try {action();} catch(const exception &) {return true;}
    return false;
}
int main(){
    auto base=fs::current_path();
    auto test=fs::temp_directory_path()/("GymVerify"+to_string(chrono::steady_clock::now().time_since_epoch().count()));
    if(!fs::create_directory(test))return 2;
    fs::current_path(test);
    fs::create_directory("data");
    try {
        for(string file:{"members","payments","equipment","schedule","pt"}) Store::write(Store::path(file),"");
        Store::write("data/accounts.txt","test|Example123|0\nclerk|Example456|1\n");
        GymApp app;
        app.start();
        auto &user=app.accounts();
        CHECK(blocked([&]{app.getMembers();}));
        CHECK(user.login("clerk","Example456"));
        CHECK(!user.changePassword("Example456","Example789","Example789").success);
        user.logout();
        CHECK(!IsLoggedIn() && !IsAdmin());
        CHECK(!user.login("test","WrongPass"));
        CHECK(user.login("test","Example123"));
        CHECK(!user.changePassword("WrongPass","Example789","Example789").success);
        CHECK(!user.changePassword("Example123","Example789","Mismatch").success);
        CHECK(!user.changePassword("Example123","short","short").success);
        CHECK(user.changePassword("Example123","Example789","Example789").success);
        CHECK(IsAdmin() && CurrentUsername()=="test");
        app.start();
        CHECK(!user.login("test","Example123"));
        CHECK(user.login("test","Example789"));
        CHECK(user.changePassword("Example789","Example123","Example123").success);
        CHECK(user.login("clerk","Example456"));
        CHECK(app.AddMember("HV001","Lan","0900000001","Basic 1 Thang").success);
        const auto &m=app.getMembers();
        const auto &p=app.getPayments();
        CHECK(m[0].pending() && !m[0].isEnabled() && p[0].pending());
        CHECK(!app.AddMember("HV002","An","0900000001","Basic 1 Thang").success);
        CHECK(!app.RenewPlan(0,"VIP 12 Thang").success);
        CHECK(!app.RecordVisit("HV001",true).success);
        CHECK(!app.RecordVisit("HV404",true).success);
        CHECK(blocked([&]{app.DeleteMember(0);}));
        CHECK(blocked([&]{app.CancelPayment(0,"test");}));
        CHECK(blocked([&]{app.history();}));
        CHECK(blocked([&]{app.DeleteEquipment(0);}));
        CHECK(blocked([&]{PaymentService::GetRevenueStats(p);}));
        CHECK(app.ConfirmPayment(0).success && p[0].paid());
        CHECK(!app.ConfirmPayment(0).success && p[0].getAmount()==300000);
        CHECK(m[0].isEnabled() && m[0].billId()==p[0].getId());
        CHECK(app.RecordVisit("HV001",true).success);
        CHECK(!app.RecordVisit("HV001",true).success);
        CHECK(app.RenewPlan(0,"VIP 12 Thang").success);
        CHECK(m[0].getPlan()=="Basic 1 Thang" && p[1].pending());
        CHECK(app.ConfirmPayment(1).success);
        CHECK(m[0].getPlan()=="Basic 1 Thang" && p[1].startDate()==m[0].getEndDate());
        CHECK(p[1].getAmount()==2500000);
        CHECK(DashboardService::GetSummary(m,app.getEquipment(),p).totalRevenue==0);
        app.start();
        CHECK(user.login("test","Example123"));
        CHECK(app.insideCount()==1 && app.inside("HV001"));
        CHECK(!app.CancelPayment(1,"test").success);
        CHECK(app.RecordVisit("HV001",false).success);
        CHECK(!app.RecordVisit("HV001",false).success);
        CHECK(PaymentService::GetRevenueStats(p).revTotal==2800000);
        CHECK(!app.CancelPayment(1,"").success);
        CHECK(!app.CancelPayment(0,"test").success);
        CHECK(!app.DeleteMember(0).success);
        CHECK(app.CancelPayment(1,"Nhap sai").success && m[0].isEnabled());
        CHECK(app.CancelPayment(0,"Hoan tien").success && !m[0].isEnabled());
        CHECK(p.size()==2 && p[0].cancelled() && PaymentService::GetRevenueStats(p).revTotal==0);
        CHECK(app.DeleteMember(0).success);
        CHECK(DashboardService::GetSummary(m,app.getEquipment(),p).monthly[5]==1);
        CHECK(app.RestoreMember().success);
        CHECK(app.RenewPlan(0,"Basic 3 Thang").success);
        CHECK(!app.DeleteMember(0).success);
        CHECK(app.CancelPayment(2,"Khach doi y").success);
        CHECK(app.SavePT(false,-1,"PT001","Binh","0900000002","Yoga","Ca Sáng (06h-12h)").success);
        int d=0,b=0,y=0;
        auto schedule=[&](string time,string name,string room){
            return app.SaveClass(false,-1,GetTodayDateString(),time,name,"PT001",room,"Sắp diễn ra",d,b,y).success;
        };
        CHECK(!schedule("17:00 - 18:00","Yoga","Phòng Yoga"));
        CHECK(!schedule("07:00 - 08:00","Kickboxing","Khu Kickboxing"));
        CHECK(schedule("06:00 - 07:00","Yoga","Phòng Yoga"));
        CHECK(!schedule("06:30 - 07:30","Yoga","Phòng Yoga"));
        CHECK(!schedule("06:30 - 07:30","Yoga","Phòng Group X"));
        CHECK(schedule("07:00 - 08:00","Yoga","Phòng Yoga"));
        CHECK(!app.DeletePT(0).success);
        CHECK(!app.SavePT(true,0,"PT001","Binh","0900000002","Yoga","Linh hoạt",false).success);
        CHECK(app.SavePT(false,-1,"PT002","Hai","0900000003","Yoga","Linh hoạt",false).success);
        CHECK(!app.SaveClass(false,-1,GetTodayDateString(),"09:00 - 10:00","Yoga","PT002",
                            "Phòng Yoga","Sắp diễn ra",d,b,y).success);
        CHECK(app.SaveEquipment(false,-1,"TB001","Bike","Máy Cardio","2","Đang hoạt động").success);
        CHECK(user.login("clerk","Example456"));
        CHECK(!app.SaveEquipment(true,0,"TB001","New","Máy Cardio","2","Đang hoạt động").success);
        CHECK(app.SaveEquipment(true,0,"TB001","Bike","Máy Cardio","2","Cần bảo trì").success);
        CHECK(user.login("test","Example123"));
        CHECK(app.history().size()>=10);
        app.start();
        CHECK(user.login("test","Example123") && m.size()==1 && p.size()==3);
        CHECK(app.insideCount()==0 && app.getVisits().size()==1);
        CHECK(p[1].cancelReason()=="Nhap sai" && p[0].cancelled());
        auto before=Store::readAll("members");
        fs::create_directory("data/payments.txt.tmp");
        CHECK(blocked([&]{app.AddMember("HV002","Nam","0900000010","Basic 1 Thang");}));
        CHECK(m.size()==1 && Store::readAll("members")==before && Store::next("HV")=="HV002");
        fs::remove("data/payments.txt.tmp");
        CHECK(app.AddMember("HV002","Nam","0900000010","Basic 1 Thang").success);
        CHECK(app.ConfirmPayment(3).success && app.RecordVisit("HV002",true).success);
        GymList<Member> rows;
        for(int i=120;i>=0;--i) rows.push_back(Member("HV"+to_string(i)));
        MemberIndex order;
        order.build(rows);
        for(int i=0;i<=120;i++)CHECK(order.find(rows,"HV"+to_string(i))==120-i);
        CHECK(order.find(rows,"none")==-1);
        CHECK(AddMonthsToDate("31/01/2024",1)=="29/02/2024");
        Store::write("data/payments.txt","");
        CHECK(blocked([&]{app.start();}));
        cout<<countPass<<" checks passed\n";
    } catch (const exception &ex) {
        cerr<<countPass<<" passed. "<<ex.what()<<endl;
        fs::current_path(base); fs::remove_all(test); return 1;
    }
    fs::current_path(base); fs::remove_all(test);
}
