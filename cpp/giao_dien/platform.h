// Phần phụ thuộc hệ điều hành: tiếng Việt trên Console, thư mục làm việc.
#pragma once
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <direct.h>
#include <io.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif
#include <fstream>
#include <iostream>
#include <string>

struct EndOfInput {};

// Người dùng đang gõ trực tiếp (không phải đọc lệnh từ tệp)
inline bool interactive() {
#ifdef _WIN32
    return _isatty(_fileno(stdin)) != 0;
#else
    return isatty(0) != 0;
#endif
}
inline void pauseMs(int ms) {
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    usleep((useconds_t)ms * 1000);
#endif
}

inline void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
}

inline bool dataHere() { return (bool)std::ifstream("data/quan_osm.json"); }

// Chuyển tới thư mục chứa "data", kể cả khi IDE đặt tệp .exe ở thư mục con
inline bool enterProjectDir() {
    if (!dataHere()) {
#ifdef _WIN32
        wchar_t buf[MAX_PATH];
        DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH);
        std::wstring p(buf, n);
        size_t slash = p.find_last_of(L"\\/");
        if (slash != std::wstring::npos) SetCurrentDirectoryW(p.substr(0, slash).c_str());
#endif
        for (int i = 0; i < 3 && !dataHere(); ++i) {
#ifdef _WIN32
            if (_chdir("..") != 0) break;
#else
            if (chdir("..") != 0) break;
#endif
        }
    }
    if (!dataHere()) return false;
#ifdef _WIN32
    _mkdir("output");
#else
    mkdir("output", 0755);
#endif
    return true;
}

// Đọc một dòng UTF-8. Ném EndOfInput khi hết dữ liệu nhập.
inline std::string readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string line;
#ifdef _WIN32
    // Console Windows phải đọc bằng Unicode thì chữ tiếng Việt có dấu mới đúng
    if (interactive()) {
        std::wstring w;
        wchar_t buf[256];
        DWORD n = 0;
        do {
            if (!ReadConsoleW(GetStdHandle(STD_INPUT_HANDLE), buf, 256, &n, nullptr) || n == 0) throw EndOfInput();
            w.append(buf, n);
        } while (w[w.size() - 1] != L'\n');
        if (w[0] == 26) throw EndOfInput();  // Ctrl+Z
        int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
        line.resize(len);
        WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &line[0], len, nullptr, nullptr);
    } else
#endif
    if (!std::getline(std::cin, line)) throw EndOfInput();
    size_t a = line.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    return line.substr(a, line.find_last_not_of(" \t\r\n") - a + 1);
}
