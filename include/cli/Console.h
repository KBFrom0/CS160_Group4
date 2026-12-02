#ifndef CLI_CONSOLE_H
#define CLI_CONSOLE_H

#include <string>
#include "Date.h"

// Text input / output helpers for the console version of the app.
// Every read function keeps asking until the input is valid.
namespace Console {
    // Thrown when standard input is closed (Ctrl+Z, end of a piped file).
    // Cli::run() catches it, saves and exits.
    struct InputClosed {};

    const int WIDTH = 90;  // width of title bars and separator lines

    // UTF-8 output/input and ANSI colors (when the console supports them).
    void init();
    void clear();

    // Colored text. Without color support the text is returned unchanged.
    std::string green(const std::string& text);
    std::string red(const std::string& text);
    std::string blue(const std::string& text);
    std::string yellow(const std::string& text);
    std::string gray(const std::string& text);
    std::string bold(const std::string& text);

    void title(const std::string& text, const std::string& right = "");   // ==== TEXT ==== bar
    void section(const std::string& text);                               // small heading
    void separator();
    void success(const std::string& message);
    void error(const std::string& message);
    void info(const std::string& message);
    void pause(const std::string& text = "Press Enter to go back to the Dashboard...");

    // Number of characters shown on screen (UTF-8 aware, so Vietnamese names line up).
    int displayWidth(const std::string& text);
    // Pads with spaces (or cuts with "..") to exactly `width` characters.
    std::string padRight(const std::string& text, int width);
    std::string padLeft(const std::string& text, int width);

    // One line of text, with spaces trimmed at both ends.
    std::string readLine(const std::string& prompt);
    // Password: shown as '*' when typing in a console window.
    std::string readPassword(const std::string& prompt);
    // A number in [min, max].
    int readChoice(const std::string& prompt, int min, int max);
    // y / n question.
    bool confirm(const std::string& prompt);

    // dd/mm/yyyy. Empty input keeps `value` (shown in brackets as the default).
    Date readDate(const std::string& prompt, const Date& value);
    // Optional date: empty input means "no date" (returns false).
    bool readOptionalDate(const std::string& prompt, Date& value);
    // Amount in VND, > 0. "1,500,000" and "1500000" are both accepted.
    // If `current` > 0, empty input keeps it.
    long long readAmount(const std::string& prompt, long long current = 0);
    // Free text. If keepCurrent is true, empty input keeps `current` and "-" clears it.
    std::string readText(const std::string& prompt, const std::string& current = "", bool keepCurrent = false);

    std::string vnd(long long amount);          // "1,500,000 VND"
    std::string signedVnd(long long amount);    // colored "+1,500,000" / "-200,000"
}

#endif
