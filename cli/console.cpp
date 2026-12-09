#include "cli/console.h"

#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

namespace console {

#ifdef _WIN32
namespace {

std::string to_utf8(const std::wstring& wide) {
    if (wide.empty())
        return "";
    int size = WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()),
                                   nullptr, 0, nullptr, nullptr);
    std::string out(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()),
                        out.data(), size, nullptr, nullptr);
    return out;
}

std::optional<std::string> read_console_line(HANDLE in) {
    static std::wstring pending;

    while (true) {
        std::size_t end = pending.find(L'\n');
        if (end != std::wstring::npos) {
            std::wstring line = pending.substr(0, end);
            pending.erase(0, end + 1);
            if (!line.empty() && line.back() == L'\r')
                line.pop_back();
            return to_utf8(line);
        }

        wchar_t buffer[512];
        DWORD read = 0;
        if (!ReadConsoleW(in, buffer, 512, &read, nullptr) || read == 0)
            return std::nullopt;
        pending.append(buffer, read);
    }
}

}
#endif

void init() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

std::optional<std::string> read_line() {
#ifdef _WIN32
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(in, &mode))
        return read_console_line(in);
#endif
    std::string line;
    if (!std::getline(std::cin, line))
        return std::nullopt;
    if (!line.empty() && line.back() == '\r')
        line.pop_back();
    return line;
}

std::optional<std::string> prompt(const std::string& label) {
    std::cout << label << std::flush;
    return read_line();
}

std::string trim(const std::string& s) {
    const char* spaces = " \t\r\n";
    std::size_t first = s.find_first_not_of(spaces);
    if (first == std::string::npos)
        return "";
    std::size_t last = s.find_last_not_of(spaces);
    return s.substr(first, last - first + 1);
}

std::optional<std::size_t> to_number(const std::string& text) {
    std::string s = trim(text);
    if (s.empty())
        return std::nullopt;

    std::size_t value = 0;
    for (char c : s) {
        if (c < '0' || c > '9')
            return std::nullopt;
        value = value * 10 + static_cast<std::size_t>(c - '0');
    }
    return value;
}

bool confirm(const std::string& question) {
    auto answer = prompt(question + " (y/n) ");
    return answer && (*answer == "y" || *answer == "Y");
}

void print_progress(std::size_t current, std::size_t total) {
    const std::size_t width = 30;
    std::size_t filled = total ? current * width / total : width;
    std::size_t percent = total ? current * 100 / total : 100;

    std::cout << "\r[" << std::string(filled, '#') << std::string(width - filled, '.') << "] "
              << percent << "% (" << current << "/" << total << ")" << std::flush;
    if (current >= total)
        std::cout << "\n";
}

}
