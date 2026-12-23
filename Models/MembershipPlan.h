#pragma once
#include <string>
struct MembershipPlan {
    const char *name;
    int months;
    long long price;
};
inline const MembershipPlan plans[] = {{"Basic 1 Thang", 1, 300000},
                                           {"Basic 3 Thang", 3, 800000},
                                           {"VIP 6 Thang", 6, 1500000},
                                           {"VIP 12 Thang", 12, 2500000}};
inline MembershipPlan PlanFor(const std::string &name) {
    for (const MembershipPlan &p : plans)
        if (p.name == name)
            return p;
    return {"Không có gói", 0, 0};
}
