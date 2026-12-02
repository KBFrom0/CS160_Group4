#include "cli/Console.h"

#include <iostream>
#include <cstdlib>
#include <conio.h>
#include <io.h>
#include <windows.h>
#include "Format.h"

namespace {
    bool colorsOn = false;

    std::string paint(const std::string& code, const std::string& text) {
        if (!colorsOn) return text;
        return "\033[" + code + "m" + text + "\033[0m";
    }

    std::string trim(const std::string& text) {
        const char* spaces = " \t\r\n";
        size_t first = text.find_first_not_of(spaces);
        if (first == std::string::npos) return "";
        size_t last = text.find_last_not_of(spaces);
        return text.substr(first, last - first + 1);
    }

    // Removes ANSI color codes so the visible width can be measured.
    std::string stripColors(const std::string& text) {
        std::string result;
        for (size_t i = 0; i < text.size(); i++) {
            if (text[i] == '\033') {
                while (i < text.size() && text[i] != 'm') i++;
                continue;
            }
            result += text[i];
        }
        return result;
    }

    // Keeps the first `count` visible characters (UTF-8 aware).
    std::string firstChars(const std::string& text, int count) {
        std::string result;
        int seen = 0;
        for (size_t i = 0; i < text.size(); i++) {
            unsigned char c = (unsigned char)text[i];
            bool startsChar = (c & 0xC0) != 0x80;
            if (startsChar) {
                if (seen == count) break;
                seen++;
            }
            result += text[i];
        }
        return result;
    }

    bool isConsoleInput() {
        return _isatty(_fileno(stdin)) != 0;
    }
}

namespace Console {

void init() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    SetConsoleTitleA("Personal Finance Manager (CLI)");

    // Windows 10+ understands ANSI color codes once this mode is on.
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (out != INVALID_HANDLE_VALUE && GetConsoleMode(out, &mode)) {
        const DWORD ENABLE_VT = 0x0004;   // ENABLE_VIRTUAL_TERMINAL_PROCESSING
        colorsOn = SetConsoleMode(out, mode | ENABLE_VT) != 0;
    }
}

void clear() {
    if (colorsOn) {
        std::cout << "\033[2J\033[3J\033[H" << std::flush;
    } else if (_isatty(_fileno(stdout))) {
        std::system("cls");
    } else {
        std::cout << "\n\n";
    }
}

std::string green(const std::string& text)  { return paint("32", text); }
std::string red(const std::string& text)    { return paint("31", text); }
std::string blue(const std::string& text)   { return paint("36", text); }
std::string yellow(const std::string& text) { return paint("33", text); }
std::string gray(const std::string& text)   { return paint("90", text); }
std::string bold(const std::string& text)   { return paint("1", text); }

void title(const std::string& text, const std::string& right) {
    std::string bar(WIDTH, '=');
    std::cout << blue(bar) << '\n';
    std::string line = " " + text;
    if (!right.empty()) {
        int gap = WIDTH - displayWidth(line) - displayWidth(right) - 1;
        line += std::string(gap > 1 ? gap : 1, ' ') + right;
    }
    std::cout << bold(line) << '\n' << blue(bar) << '\n';
}

void section(const std::string& text) {
    std::cout << '\n' << bold(blue(text)) << '\n';
}

void separator() {
    std::cout << gray(std::string(WIDTH, '-')) << '\n';
}

void success(const std::string& message) { std::cout << green(" [OK] " + message) << '\n'; }
void error(const std::string& message)   { std::cout << red(" [!] " + message) << '\n'; }
void info(const std::string& message)    { std::cout << yellow(" " + message) << '\n'; }

void pause(const std::string& text) {
    readLine(gray(text));
}

int displayWidth(const std::string& text) {
    std::string plain = stripColors(text);
    int width = 0;
    for (size_t i = 0; i < plain.size(); i++) {
        if (((unsigned char)plain[i] & 0xC0) != 0x80) width++;
    }
    return width;
}

std::string padRight(const std::string& text, int width) {
    int shown = displayWidth(text);
    if (shown > width) return firstChars(stripColors(text), width - 2) + "..";
    return text + std::string(width - shown, ' ');
}

std::string padLeft(const std::string& text, int width) {
    int shown = displayWidth(text);
    if (shown > width) return firstChars(stripColors(text), width - 2) + "..";
    return std::string(width - shown, ' ') + text;
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) throw InputClosed();
    if (!isConsoleInput()) std::cout << line << '\n';   // echo piped input so the screen reads like a session
    return trim(line);
}

std::string readPassword(const std::string& prompt) {
    if (!isConsoleInput()) return readLine(prompt);
    std::cout << prompt << std::flush;
    std::string password;
    while (true) {
        int c = _getch();
        if (c == '\r' || c == '\n') break;
        if (c == 3 || c == 26) throw InputClosed();   // Ctrl+C / Ctrl+Z
        if (c == 0 || c == 0xE0) { _getch(); continue; }   // arrow keys etc.
        if (c == '\b') {
            if (!password.empty()) {
                password.erase(password.size() - 1);
                std::cout << "\b \b" << std::flush;
            }
            continue;
        }
        password += (char)c;
        std::cout << '*' << std::flush;
    }
    std::cout << '\n';
    return password;
}

int readChoice(const std::string& prompt, int min, int max) {
    while (true) {
        std::string text = readLine(prompt);
        bool digits = !text.empty() && text.size() <= 9;
        for (size_t i = 0; i < text.size() && digits; i++) {
            if (text[i] < '0' || text[i] > '9') digits = false;
        }
        if (digits) {
            int value = std::atoi(text.c_str());
            if (value >= min && value <= max) return value;
        }
        error("Please enter a number from " + std::to_string(min) + " to " + std::to_string(max) + ".");
    }
}

bool confirm(const std::string& prompt) {
    while (true) {
        std::string text = readLine(prompt + " (y/n): ");
        if (text == "y" || text == "Y" || text == "yes") return true;
        if (text == "n" || text == "N" || text == "no") return false;
        error("Please type y or n.");
    }
}

Date readDate(const std::string& prompt, const Date& value) {
    while (true) {
        std::string text = readLine(prompt + " " + gray("[" + value.toString() + "]") + ": ");
        if (text.empty()) return value;
        Date result;
        if (Date::parse(text, result)) return result;
        error("Invalid date. Use dd/mm/yyyy, for example " + Date::today().toString() + ".");
    }
}

bool readOptionalDate(const std::string& prompt, Date& value) {
    while (true) {
        std::string text = readLine(prompt + ": ");
        if (text.empty()) return false;
        if (Date::parse(text, value)) return true;
        error("Invalid date. Use dd/mm/yyyy, or leave it empty.");
    }
}

long long readAmount(const std::string& prompt, long long current) {
    while (true) {
        std::string hint = current > 0 ? " " + gray("[" + Format::money(current) + "]") : "";
        std::string text = readLine(prompt + hint + ": ");
        if (text.empty() && current > 0) return current;

        std::string digits;
        bool valid = !text.empty();
        for (size_t i = 0; i < text.size() && valid; i++) {
            char c = text[i];
            if (c >= '0' && c <= '9') digits += c;
            else if (c != ',' && c != '.' && c != ' ' && c != '_') valid = false;
        }
        if (valid && !digits.empty() && digits.size() <= 15) {
            long long amount = std::atoll(digits.c_str());
            if (amount > 0) return amount;
        }
        error("Amount must be a whole number greater than 0, e.g. 150000 or 1,500,000.");
    }
}

std::string readText(const std::string& prompt, const std::string& current, bool keepCurrent) {
    if (!keepCurrent) return readLine(prompt + ": ");
    std::string hint = current.empty() ? "(empty)" : current;
    std::string text = readLine(prompt + " " + gray("[" + hint + "]") + ": ");
    if (text.empty()) return current;
    if (text == "-") return "";
    return text;
}

std::string vnd(long long amount) {
    return Format::money(amount) + " VND";
}

std::string signedVnd(long long amount) {
    std::string text = Format::signedMoney(amount);
    if (amount > 0) return green(text);
    if (amount < 0) return red(text);
    return text;
}

}
