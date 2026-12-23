#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_ME
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif
#include "Storage.h"

// Hệ điều hành tự nhả khóa file khi chương trình kết thúc.
void Store::lockDatabase() {
#ifdef _WIN32
    static HANDLE file = CreateFileA("data/.lock", GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                                     FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        throw runtime_error("Data dang duoc su dung hoac khong co quyen ghi");
#else
    static int file = open("data/.lock", O_CREAT | O_RDWR, 0600);
    if (file < 0 || flock(file, LOCK_EX | LOCK_NB) != 0)
        throw runtime_error("Data dang duoc su dung hoac khong co quyen ghi");
#endif
}

