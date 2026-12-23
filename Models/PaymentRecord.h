#pragma once
#include <string>
using namespace std;

enum class PaymentStatus { Paid, Unpaid, Cancelled };
class PaymentRecord {
    string paymentId, memberId, name, plan;
    long long amount;
    string date;
    PaymentStatus status;
    string start = "-", end = "-", reason = "-";

  public:
    PaymentRecord(string pid = "", string mid = "", long long amt = 0, string when = "",
                  string st = "Chua thanh toan", string who = "", string package = "")
        : paymentId(pid), memberId(mid), name(who), plan(package), amount(amt), date(when),
          status(st == "Da thanh toan" ? PaymentStatus::Paid :
                 st == "Da huy" ? PaymentStatus::Cancelled : PaymentStatus::Unpaid) {}
    string getPaymentId() const { return paymentId; }
    string getId() const { return paymentId; }
    string getMemberId() const { return memberId; }
    string getMemberName() const { return name; }
    string getPlan() const { return plan; }
    long long getAmount() const { return amount; }
    string getDate() const { return date; }
    bool paid() const { return status == PaymentStatus::Paid; }
    bool cancelled() const { return status == PaymentStatus::Cancelled; }
    bool pending() const { return status == PaymentStatus::Unpaid; }
    string startDate() const { return start; }
    string endDate() const { return end; }
    string cancelReason() const { return reason; }
    void setPeriod(string first, string last) { start = first; end = last; }
    void cancel(string note) { status = PaymentStatus::Cancelled; reason = note; }
    string getStatus() const { if (cancelled()) return "Da huy"; return paid() ? "Da thanh toan" : "Chua thanh toan"; }
};
