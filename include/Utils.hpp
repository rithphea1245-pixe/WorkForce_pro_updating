#pragma once

#include <filesystem>
#include <limits>
#include <string>
#include <vector>

namespace ui {
namespace color {
inline constexpr const char* reset = "\033[0m";
inline constexpr const char* bold = "\033[1m";
inline constexpr const char* dim = "\033[2m";
inline constexpr const char* red = "\033[31m";
inline constexpr const char* green = "\033[32m";
inline constexpr const char* yellow = "\033[33m";
inline constexpr const char* blue = "\033[34m";
inline constexpr const char* magenta = "\033[35m";
inline constexpr const char* cyan = "\033[36m";
inline constexpr const char* white = "\033[37m";
inline constexpr const char* brightBlack = "\033[90m";
inline constexpr const char* brightRed = "\033[91m";
inline constexpr const char* brightGreen = "\033[92m";
inline constexpr const char* brightYellow = "\033[93m";
inline constexpr const char* brightBlue = "\033[94m";
inline constexpr const char* brightMagenta = "\033[95m";
inline constexpr const char* brightCyan = "\033[96m";
}

void setupConsole();
void clearScreen();
void pause();
int terminalWidth();

// Counts the real terminal width of text. It ignores ANSI color codes and treats
// emojis / CJK characters as wider than normal ASCII text. This makes centered
// tables, borders, and titles much more accurate on Windows Terminal / VS Code.
std::string stripAnsi(const std::string& text);
int visibleLength(const std::string& text);
std::string leftPadding(int contentWidth);

std::string trim(const std::string& value);
std::string toLower(std::string value);
std::string todayDate();
std::filesystem::path projectRoot();
std::filesystem::path dataDirectory();
std::string money(double value);

void printCentered(const std::string& text, const std::string& ansiColor = "");
void printCenteredBlock(const std::string& block, const std::string& ansiColor = "");
void printSuccess(const std::string& message);
void printError(const std::string& message);
void printWarning(const std::string& message);
void printInfo(const std::string& message);

void printShadowTitle(const std::string& title, const std::string& emoji, const std::string& ansiColor = color::brightCyan);
void printAnsiShadowTitle(const std::string& title, const std::string& ansiColor = color::brightMagenta);
void printSectionTitle(const std::string& title, const std::string& emoji = "✨");

std::string inputLine(const std::string& prompt);
int inputInt(
    const std::string& prompt,
    int minValue = (std::numeric_limits<int>::min)(),
    int maxValue = (std::numeric_limits<int>::max)()
);
double inputDouble(const std::string& prompt, double minValue = -1.0e18, double maxValue = 1.0e18);

std::string makeId(const std::string& prefix, int nextNumber, int width = 3);
// ── Arrow-key navigation ──────────────────────────────────────────────────────
namespace key {
    constexpr int UP    = 1001;
    constexpr int DOWN  = 1002;
    constexpr int ENTER = 13;
}
int readKey();

} // namespace ui
