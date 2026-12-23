#ifndef SERVICE_RESULT_H
#define SERVICE_RESULT_H

#include <string>
#include <cstdint>

struct ServiceResult {
    bool success;
    std::string message;
};

std::uint64_t DataRevision();
#endif