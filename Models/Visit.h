#pragma once
#include <string>
struct Visit {
    std::string memberId, arrival, departure;
    bool open() const { return departure == "-"; }
};
