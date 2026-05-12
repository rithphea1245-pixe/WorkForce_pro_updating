#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <io.h>
#include <fcntl.h>
#endif

#include "Utils.hpp"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

#ifdef _WIN32
    #include <windows.h>
    #include <conio.h>
    #ifdef max
        #undef max
    #endif
    #ifdef min
        #undef min
    #endif
#else
    #include <termios.h>
    #include <unistd.h>
#endif

namespace ui {
namespace {
std::string repeatText(const std::string& text, int count) {
    std::string result;
    for (int i = 0; i < count; ++i) result += text;
    return result;
}

bool isCombiningMark(unsigned int codepoint) {
    return (codepoint >= 0x0300 && codepoint <= 0x036F) ||
           (codepoint >= 0x1AB0 && codepoint <= 0x1AFF) ||
           (codepoint >= 0x1DC0 && codepoint <= 0x1DFF) ||
           (codepoint >= 0x20D0 && codepoint <= 0x20FF) ||
           codepoint == 0x200D ||
           (codepoint >= 0xFE00 && codepoint <= 0xFE0F) ||
           (codepoint >= 0xFE20 && codepoint <= 0xFE2F) ||
           (codepoint >= 0xE0100 && codepoint <= 0xE01EF);
}

bool isWideCodepoint(unsigned int codepoint) {
    return (codepoint >= 0x1100 && codepoint <= 0x115F) ||
           (codepoint >= 0x2329 && codepoint <= 0x232A) ||
           (codepoint >= 0x2E80 && codepoint <= 0xA4CF) ||
           (codepoint >= 0xAC00 && codepoint <= 0xD7A3) ||
           (codepoint >= 0xF900 && codepoint <= 0xFAFF) ||
           (codepoint >= 0xFE10 && codepoint <= 0xFE19) ||
           (codepoint >= 0xFE30 && codepoint <= 0xFE6F) ||
           (codepoint >= 0xFF00 && codepoint <= 0xFF60) ||
           (codepoint >= 0xFFE0 && codepoint <= 0xFFE6) ||
           (codepoint >= 0x1F000 && codepoint <= 0x1FAFF); // most emoji blocks
}

bool isDefaultEmojiCodepoint(unsigned int codepoint) {
    return (codepoint >= 0x1F000 && codepoint <= 0x1FAFF) ||
           codepoint == 0x2705 || // white heavy check mark
           codepoint == 0x274C || // cross mark
           codepoint == 0x2795 || // heavy plus sign
           codepoint == 0x2757 || // exclamation
           codepoint == 0x2753 || // question mark
           codepoint == 0x23F0 || // alarm clock
           codepoint == 0x23F3 || // hourglass
           codepoint == 0x26D4 || // no entry
           codepoint == 0x231A ||
           codepoint == 0x231B;
}

bool isEmojiCapableCodepoint(unsigned int codepoint) {
    return (codepoint >= 0x2100 && codepoint <= 0x27BF) ||
           (codepoint >= 0x2B00 && codepoint <= 0x2BFF) ||
           isDefaultEmojiCodepoint(codepoint);
}

bool isNarrowWindowsEmoji(unsigned int codepoint) {
    return codepoint == 0x2139 ||  // information source
           codepoint == 0x21A9 ||  // leftwards arrow with hook
           codepoint == 0x26A0 ||  // warning
           codepoint == 0x26A7 ||  // gender symbol
           codepoint == 0x270F ||  // pencil
           codepoint == 0x1F6E1 || // shield
           codepoint == 0x1F5D1;   // wastebasket
}

std::size_t decodeUtf8Codepoint(const std::string& text, std::size_t index, unsigned int& codepoint) {
    unsigned char ch = static_cast<unsigned char>(text[index]);
    std::size_t advance = 1;

    if ((ch & 0x80) == 0) {
        codepoint = ch;
    } else if ((ch & 0xE0) == 0xC0 && index + 1 < text.size()) {
        codepoint = ((ch & 0x1F) << 6) |
                    (static_cast<unsigned char>(text[index + 1]) & 0x3F);
        advance = 2;
    } else if ((ch & 0xF0) == 0xE0 && index + 2 < text.size()) {
        codepoint = ((ch & 0x0F) << 12) |
                    ((static_cast<unsigned char>(text[index + 1]) & 0x3F) << 6) |
                    (static_cast<unsigned char>(text[index + 2]) & 0x3F);
        advance = 3;
    } else if ((ch & 0xF8) == 0xF0 && index + 3 < text.size()) {
        codepoint = ((ch & 0x07) << 18) |
                    ((static_cast<unsigned char>(text[index + 1]) & 0x3F) << 12) |
                    ((static_cast<unsigned char>(text[index + 2]) & 0x3F) << 6) |
                    (static_cast<unsigned char>(text[index + 3]) & 0x3F);
        advance = 4;
    } else {
        codepoint = ch;
    }

    return advance;
}

int codepointWidth(unsigned int codepoint, bool emojiPresentation = false) {
    if (codepoint == 0 || isCombiningMark(codepoint)) return 0;
    if (codepoint < 32 || (codepoint >= 0x7F && codepoint < 0xA0)) return 0;
    if (emojiPresentation && isNarrowWindowsEmoji(codepoint)) return 1;
    if (emojiPresentation && isEmojiCapableCodepoint(codepoint)) return 2;
    if (isDefaultEmojiCodepoint(codepoint)) return 2;
    return isWideCodepoint(codepoint) ? 2 : 1;
}

std::vector<std::string> glyphFor(char ch) {
    switch (ch) {
        case 'A': return {" ███ ", "█   █", "█████", "█   █", "█   █"};
        case 'B': return {"████ ", "█   █", "████ ", "█   █", "████ "};
        case 'C': return {" ████", "█    ", "█    ", "█    ", " ████"};
        case 'D': return {"████ ", "█   █", "█   █", "█   █", "████ "};
        case 'E': return {"█████", "█    ", "████ ", "█    ", "█████"};
        case 'F': return {"█████", "█    ", "████ ", "█    ", "█    "};
        case 'G': return {" ████", "█    ", "█ ███", "█   █", " ███ "};
        case 'H': return {"█   █", "█   █", "█████", "█   █", "█   █"};
        case 'I': return {"█████", "  █  ", "  █  ", "  █  ", "█████"};
        case 'J': return {"█████", "   █ ", "   █ ", "█  █ ", " ██  "};
        case 'K': return {"█   █", "█  █ ", "███  ", "█  █ ", "█   █"};
        case 'L': return {"█    ", "█    ", "█    ", "█    ", "█████"};
        case 'M': return {"█   █", "██ ██", "█ █ █", "█   █", "█   █"};
        case 'N': return {"█   █", "██  █", "█ █ █", "█  ██", "█   █"};
        case 'O': return {" ███ ", "█   █", "█   █", "█   █", " ███ "};
        case 'P': return {"████ ", "█   █", "████ ", "█    ", "█    "};
        case 'Q': return {" ███ ", "█   █", "█ █ █", "█  ██", " ████"};
        case 'R': return {"████ ", "█   █", "████ ", "█  █ ", "█   █"};
        case 'S': return {" ████", "█    ", " ███ ", "    █", "████ "};
        case 'T': return {"█████", "  █  ", "  █  ", "  █  ", "  █  "};
        case 'U': return {"█   █", "█   █", "█   █", "█   █", " ███ "};
        case 'V': return {"█   █", "█   █", "█   █", " █ █ ", "  █  "};
        case 'W': return {"█   █", "█   █", "█ █ █", "██ ██", "█   █"};
        case 'X': return {"█   █", " █ █ ", "  █  ", " █ █ ", "█   █"};
        case 'Y': return {"█   █", " █ █ ", "  █  ", "  █  ", "  █  "};
        case 'Z': return {"█████", "   █ ", "  █  ", " █   ", "█████"};
        case '0': return {" ███ ", "█  ██", "█ █ █", "██  █", " ███ "};
        case '1': return {"  █  ", " ██  ", "  █  ", "  █  ", "█████"};
        case '2': return {"████ ", "    █", " ███ ", "█    ", "█████"};
        case '3': return {"████ ", "    █", " ███ ", "    █", "████ "};
        case '4': return {"█  █ ", "█  █ ", "█████", "   █ ", "   █ "};
        case '5': return {"█████", "█    ", "████ ", "    █", "████ "};
        case '6': return {" ███ ", "█    ", "████ ", "█   █", " ███ "};
        case '7': return {"█████", "   █ ", "  █  ", " █   ", "█    "};
        case '8': return {" ███ ", "█   █", " ███ ", "█   █", " ███ "};
        case '9': return {" ███ ", "█   █", " ████", "    █", " ███ "};
        case '-': return {"     ", "     ", "█████", "     ", "     "};
        case ':': return {"     ", "  █  ", "     ", "  █  ", "     "};
        case ' ': return {"   ", "   ", "   ", "   ", "   "};
        default:  return {"████ ", "   █ ", "  █  ", "     ", "  █  "};
    }
}

std::vector<std::string> blockBanner(const std::string& title) {
    std::vector<std::string> rows(5);
    for (unsigned char raw : title) {
        char ch = static_cast<char>(std::toupper(raw));
        auto glyph = glyphFor(ch);
        for (std::size_t row = 0; row < rows.size(); ++row) {
            rows[row] += glyph[row];
            rows[row] += ' ';
        }
    }
    return rows;
}

std::vector<std::string> ansiShadowGlyph(char ch) {
    switch (ch) {
        case 'A': return {" █████╗ ", "██╔══██╗", "███████║", "██╔══██║", "██║  ██║", "╚═╝  ╚═╝"};
        case 'B': return {"██████╗ ", "██╔══██╗", "██████╔╝", "██╔══██╗", "██████╔╝", "╚═════╝ "};
        case 'C': return {" ██████╗", "██╔════╝", "██║     ", "██║     ", "╚██████╗", " ╚═════╝"};
        case 'D': return {"██████╗ ", "██╔══██╗", "██║  ██║", "██║  ██║", "██████╔╝", "╚═════╝ "};
        case 'E': return {"███████╗", "██╔════╝", "█████╗  ", "██╔══╝  ", "███████╗", "╚══════╝"};
        case 'F': return {"███████╗", "██╔════╝", "█████╗  ", "██╔══╝  ", "██║     ", "╚═╝     "};
        case 'G': return {" ██████╗ ", "██╔════╝ ", "██║  ███╗", "██║   ██║", "╚██████╔╝", " ╚═════╝ "};
        case 'H': return {"██╗  ██╗", "██║  ██║", "███████║", "██╔══██║", "██║  ██║", "╚═╝  ╚═╝"};
        case 'I': return {"██╗", "██║", "██║", "██║", "██║", "╚═╝"};
        case 'J': return {"     ██╗", "     ██║", "     ██║", "██   ██║", "╚█████╔╝", " ╚════╝ "};
        case 'K': return {"██╗  ██╗", "██║ ██╔╝", "█████╔╝ ", "██╔═██╗ ", "██║  ██╗", "╚═╝  ╚═╝"};
        case 'L': return {"██╗     ", "██║     ", "██║     ", "██║     ", "███████╗", "╚══════╝"};
        case 'M': return {"███╗   ███╗", "████╗ ████║", "██╔████╔██║", "██║╚██╔╝██║", "██║ ╚═╝ ██║", "╚═╝     ╚═╝"};
        case 'N': return {"███╗   ██╗", "████╗  ██║", "██╔██╗ ██║", "██║╚██╗██║", "██║ ╚████║", "╚═╝  ╚═══╝"};
        case 'O': return {" ██████╗ ", "██╔═══██╗", "██║   ██║", "██║   ██║", "╚██████╔╝", " ╚═════╝ "};
        case 'P': return {"██████╗ ", "██╔══██╗", "██████╔╝", "██╔═══╝ ", "██║     ", "╚═╝     "};
        case 'Q': return {" ██████╗ ", "██╔═══██╗", "██║   ██║", "██║▄▄ ██║", "╚██████╔╝", " ╚══▀▀═╝ "};
        case 'R': return {"██████╗ ", "██╔══██╗", "██████╔╝", "██╔══██╗", "██║  ██║", "╚═╝  ╚═╝"};
        case 'S': return {"███████╗", "██╔════╝", "███████╗", "╚════██║", "███████║", "╚══════╝"};
        case 'T': return {"████████╗", "╚══██╔══╝", "   ██║   ", "   ██║   ", "   ██║   ", "   ╚═╝   "};
        case 'U': return {"██╗   ██╗", "██║   ██║", "██║   ██║", "██║   ██║", "╚██████╔╝", " ╚═════╝ "};
        case 'V': return {"██╗   ██╗", "██║   ██║", "██║   ██║", "╚██╗ ██╔╝", " ╚████╔╝ ", "  ╚═══╝  "};
        case 'W': return {"██╗    ██╗", "██║    ██║", "██║ █╗ ██║", "██║███╗██║", "╚███╔███╔╝", " ╚══╝╚══╝ "};
        case 'X': return {"██╗  ██╗", "╚██╗██╔╝", " ╚███╔╝ ", " ██╔██╗ ", "██╔╝ ██╗", "╚═╝  ╚═╝"};
        case 'Y': return {"██╗   ██╗", "╚██╗ ██╔╝", " ╚████╔╝ ", "  ╚██╔╝  ", "   ██║   ", "   ╚═╝   "};
        case 'Z': return {"███████╗", "╚══███╔╝", "  ███╔╝ ", " ███╔╝  ", "███████╗", "╚══════╝"};
        case '0': return {" ██████╗ ", "██╔═████╗", "██║██╔██║", "████╔╝██║", "╚██████╔╝", " ╚═════╝ "};
        case '1': return {" ██╗", "███║", "╚██║", " ██║", " ██║", " ╚═╝"};
        case '2': return {"██████╗ ", "╚════██╗", " █████╔╝", "██╔═══╝ ", "███████╗", "╚══════╝"};
        case '3': return {"██████╗ ", "╚════██╗", " █████╔╝", " ╚═══██╗", "██████╔╝", "╚═════╝ "};
        case '4': return {"██╗  ██╗", "██║  ██║", "███████║", "╚════██║", "     ██║", "     ╚═╝"};
        case '5': return {"███████╗", "██╔════╝", "███████╗", "╚════██║", "███████║", "╚══════╝"};
        case '6': return {" ██████╗ ", "██╔════╝ ", "███████╗ ", "██╔═══██╗", "╚██████╔╝", " ╚═════╝ "};
        case '7': return {"███████╗", "╚════██║", "    ██╔╝", "   ██╔╝ ", "   ██║  ", "   ╚═╝  "};
        case '8': return {" █████╗ ", "██╔══██╗", "╚█████╔╝", "██╔══██╗", "╚█████╔╝", " ╚════╝ "};
        case '9': return {" █████╗ ", "██╔══██╗", "╚██████║", " ╚═══██║", " █████╔╝", " ╚════╝ "};
        case ' ': return {"    ", "    ", "    ", "    ", "    ", "    "};
        default:  return {"██████╗ ", "╚════██╗", " █████╔╝", " ╚═══╝ ", "   ██╗  ", "   ╚═╝  "};
    }
}

std::vector<std::string> ansiShadowBanner(const std::string& title) {
    std::vector<std::string> rows(6);
    for (unsigned char raw : title) {
        char ch = static_cast<char>(std::toupper(raw));
        auto glyph = ansiShadowGlyph(ch);
        for (std::size_t row = 0; row < rows.size(); ++row) {
            rows[row] += glyph[row];
            rows[row] += ' ';
        }
    }
    return rows;
}

std::vector<std::string> asciiBanner(const std::string& title) {
    std::string upper = title;
    std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });

    if (upper == "MAIN MENU" ||
        upper == "LOGIN" ||
        upper == "GOOD BYE" ||
        upper == "EXIT" ||
        upper == "SORT WORKERS" ||
        upper == "ADMIN DASHBOARD" ||
        upper == "MANAGER DASHBOARD" ||
        upper == "WORKER DASHBOARD" ||
        upper == "GUEST DASHBOARD") {
        return ansiShadowBanner(upper);
    }

    if (upper == "MAIN MENU") {
        return {
            "███╗   ███╗ █████╗ ██╗███╗   ██╗    ███╗   ███╗███████╗███╗   ██╗██╗   ██╗",
            "████╗ ████║██╔══██╗██║████╗  ██║    ████╗ ████║██╔════╝████╗  ██║██║   ██║",
            "██╔████╔██║███████║██║██╔██╗ ██║    ██╔████╔██║█████╗  ██╔██╗ ██║██║   ██║",
            "██║╚██╔╝██║██╔══██║██║██║╚██╗██║    ██║╚██╔╝██║██╔══╝  ██║╚██╗██║██║   ██║",
            "██║ ╚═╝ ██║██║  ██║██║██║ ╚████║    ██║ ╚═╝ ██║███████╗██║ ╚████║╚██████╔╝",
            "╚═╝     ╚═╝╚═╝  ╚═╝╚═╝╚═╝  ╚═══╝    ╚═╝     ╚═╝╚══════╝╚═╝  ╚═══╝ ╚═════╝ "
        };
    }

    return blockBanner(upper);
}

std::vector<std::string> splitWords(const std::string& value) {
    std::vector<std::string> words;
    std::istringstream input(value);
    std::string word;
    while (input >> word) words.push_back(word);
    return words;
}

} // namespace

void setupConsole() {
#ifdef _WIN32
    // Force UTF-8 so emoji render correctly
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    // Enable ANSI escape codes (colors)
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    if (output != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(output, &mode)) {
            mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING
                  | ENABLE_PROCESSED_OUTPUT;
            SetConsoleMode(output, mode);
        }
    }

    // Keep sync so both cout and printf work correctly
    std::ios::sync_with_stdio(true);
    std::cout.flush();
#endif
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pause() {
    std::cout << "\n";
    printCentered("Press ENTER to continue...", color::brightBlack);
    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
}

int terminalWidth() {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
        return csbi.srWindow.Right - csbi.srWindow.Left + 1;
    }
#else
    const char* columns = std::getenv("COLUMNS");
    if (columns != nullptr) {
        try {
            return (std::max)(80, std::stoi(columns));
        } catch (...) {
            return 100;
        }
    }
#endif
    return 100;
}

std::string stripAnsi(const std::string& text) {
    std::string result;
    result.reserve(text.size());

    for (std::size_t i = 0; i < text.size(); ++i) {
        unsigned char ch = static_cast<unsigned char>(text[i]);
        if (ch == 0x1B && i + 1 < text.size() && text[i + 1] == '[') {
            i += 2;
            while (i < text.size()) {
                unsigned char end = static_cast<unsigned char>(text[i]);
                if (end >= 0x40 && end <= 0x7E) break;
                ++i;
            }
        } else {
            result.push_back(text[i]);
        }
    }

    return result;
}

int visibleLength(const std::string& text) {
    std::string clean = stripAnsi(text);
    int width = 0;

    for (std::size_t i = 0; i < clean.size();) {
        unsigned int codepoint = 0;
        std::size_t advance = decodeUtf8Codepoint(clean, i, codepoint);

        bool emojiPresentation = false;
        if (i + advance < clean.size()) {
            unsigned int nextCodepoint = 0;
            decodeUtf8Codepoint(clean, i + advance, nextCodepoint);
            emojiPresentation = (nextCodepoint == 0xFE0F);
        }

        width += codepointWidth(codepoint, emojiPresentation);
        i += advance;
    }

    return width;
}

std::string leftPadding(int contentWidth) {
    int width = terminalWidth();
    int padding = (width - contentWidth) / 2;
    return std::string((std::max)(0, padding), ' ');
}

std::string trim(const std::string& value) {
    auto begin = value.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) return "";
    auto end = value.find_last_not_of(" \t\r\n");
    return value.substr(begin, end - begin + 1);
}

std::string toLower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

std::string todayDate() {
    auto now = std::chrono::system_clock::now();
    std::time_t current = std::chrono::system_clock::to_time_t(now);
    std::tm localTime{};
#ifdef _WIN32
    localtime_s(&localTime, &current);
#else
    localtime_r(&current, &localTime);
#endif
    std::ostringstream out;
    out << std::put_time(&localTime, "%Y-%m-%d");
    return out.str();
}

std::filesystem::path projectRoot() {
#ifdef PROJECT_ROOT
    return std::filesystem::path(PROJECT_ROOT);
#else
    return std::filesystem::current_path();
#endif
}

std::filesystem::path dataDirectory() {
    auto exeData = std::filesystem::current_path() / "data";
    auto sourceData = projectRoot() / "data";

    if (std::filesystem::exists(sourceData)) {
        std::filesystem::create_directories(sourceData);
        return sourceData;
    }

    std::filesystem::create_directories(exeData);
    return exeData;
}

std::string money(double value) {
    std::ostringstream out;
    out << "$" << std::fixed << std::setprecision(2) << value;
    return out.str();
}

void printCentered(const std::string& text, const std::string& ansiColor) {
    std::cout << leftPadding(visibleLength(text));
    if (!ansiColor.empty()) std::cout << ansiColor;
    std::cout << text;
    if (!ansiColor.empty()) std::cout << color::reset;
    std::cout << '\n';
}

void printCenteredBlock(const std::string& block, const std::string& ansiColor) {
    std::istringstream lines(block);
    std::string line;
    while (std::getline(lines, line)) {
        std::cout << leftPadding(visibleLength(line));
        if (!ansiColor.empty()) std::cout << ansiColor;
        std::cout << line;
        if (!ansiColor.empty()) std::cout << color::reset;
        std::cout << '\n';
    }
}

void printAnsiShadowTitle(const std::string& title, const std::string& ansiColor) {
    std::cout << "\n";
    std::vector<std::vector<std::string>> banners;
    const std::string lowerTitle = toLower(title);

    if (lowerTitle == "admin dashboard" ||
        lowerTitle == "manager dashboard" ||
        lowerTitle == "worker dashboard" ||
        lowerTitle == "guest dashboard") {
        for (const auto& word : splitWords(title)) {
            banners.push_back(ansiShadowBanner(word));
        }
    } else {
        banners.push_back(asciiBanner(title));
    }

    for (std::size_t block = 0; block < banners.size(); ++block) {
        if (block > 0) std::cout << '\n';
        for (const auto& line : banners[block]) {
            std::string visibleLine = line + " ▓";
            std::cout << leftPadding(visibleLength(visibleLine))
                      << ansiColor << line
                      << color::brightBlack << " ▓"
                      << color::reset << '\n';
        }
    }
    std::cout << "\n";
}

void printSuccess(const std::string& message) {
    printCentered("✅ " + message, color::brightGreen);
}

void printError(const std::string& message) {
    printCentered("❌ " + message, color::brightRed);
}

void printWarning(const std::string& message) {
    printCentered("⚠️  " + message, color::brightYellow);
}

void printInfo(const std::string& message) {
    printCentered("ℹ️  " + message, color::brightCyan);
}

void printShadowTitle(const std::string& title, const std::string& emoji, const std::string& ansiColor) {
    printAnsiShadowTitle(title, ansiColor);
    printSectionTitle(title, emoji);
}

void printSectionTitle(const std::string& title, const std::string& emoji) {
    const int innerWidth = 70;
    std::string content = emoji + "  " + title + "  " + emoji;
    int contentWidth = visibleLength(content);
    int left = (std::max)(1, (innerWidth - contentWidth) / 2);
    int right = (std::max)(1, innerWidth - contentWidth - left);

    std::string top = "╔" + repeatText("═", innerWidth) + "╗";
    std::string middle = "║" + std::string(left, ' ') + content + std::string(right, ' ') + "║";
    std::string bottom = "╚" + repeatText("═", innerWidth) + "╝";

    printCentered(top, color::brightMagenta);
    printCentered(middle, std::string(color::bold) + color::brightYellow);
    printCentered(bottom, color::brightMagenta);
    std::cout << "\n";
}

std::string inputLine(const std::string& prompt) {
    std::cout << leftPadding(70) << color::brightCyan << prompt << color::reset;
    std::string value;
    std::getline(std::cin, value);
    return trim(value);
}

int inputInt(const std::string& prompt, int minValue, int maxValue) {
    while (true) {
        std::string value = inputLine(prompt);
        try {
            size_t parsed = 0;
            int number = std::stoi(value, &parsed);
            if (parsed == value.size() && number >= minValue && number <= maxValue) {
                return number;
            }
        } catch (...) {}
        printError("Invalid number. Please try again.");
    }
}

double inputDouble(const std::string& prompt, double minValue, double maxValue) {
    while (true) {
        std::string value = inputLine(prompt);
        try {
            size_t parsed = 0;
            double number = std::stod(value, &parsed);
            if (parsed == value.size() && number >= minValue && number <= maxValue) {
                return number;
            }
        } catch (...) {}
        printError("Invalid amount. Please try again.");
    }
}

std::string makeId(const std::string& prefix, int nextNumber, int width) {
    std::ostringstream out;
    out << prefix << std::setw(width) << std::setfill('0') << nextNumber;
    return out.str();
}

int readKey() {
#ifdef _WIN32
    int c = _getch();
    if (c == 0 || c == 0xE0) {
        int c2 = _getch();
        if (c2 == 72) return key::UP;
        if (c2 == 80) return key::DOWN;
        return 0;
    }
    if (c == 13) return key::ENTER;
    return c;
#else
    // Set terminal to raw mode
    struct termios oldt{}, newt{};
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    int c = getchar();
    int result = c;

    if (c == 27) { // ESC sequence
        int c2 = getchar();
        if (c2 == '[') {
            int c3 = getchar();
            if (c3 == 'A') result = key::UP;
            else if (c3 == 'B') result = key::DOWN;
            else result = 0;
        } else {
            result = 0;
        }
    } else if (c == 10 || c == 13) {
        result = key::ENTER;
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return result;
#endif
}


} // namespace ui
