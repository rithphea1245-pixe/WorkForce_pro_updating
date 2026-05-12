#include "Menu.hpp"

#include "Utils.hpp"

#include <tabulate/table.hpp>

#include <algorithm>
#include <chrono>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using tabulate::Color;
using tabulate::FontAlign;
using tabulate::FontStyle;
using tabulate::Table;

namespace {

// ── ANSI colors ───────────────────────────────────────────────────────────────
#define C_RESET   "\033[0m"
#define C_RED     "\033[91m"
#define C_YELLOW  "\033[93m"
#define C_GREEN   "\033[92m"
#define C_CYAN    "\033[96m"
#define C_MAGENTA "\033[95m"
#define C_BLUE    "\033[94m"
#define C_WHITE   "\033[97m"
#define C_BOLD    "\033[1m"

const char* rainbowAnsi(int idx) {
    switch (idx % 6) {
        case 0: return C_RED;
        case 1: return C_YELLOW;
        case 2: return C_GREEN;
        case 3: return C_CYAN;
        case 4: return C_BLUE;
        default: return C_MAGENTA;
    }
}

// ── centered print helpers (use existing ui::terminalWidth) ───────────────────
void printLineCenter(const std::string& line) {
    int tw  = ui::terminalWidth();
    int len = ui::visibleLength(line);
    int pad = std::max(0, (tw - len) / 2);
    std::cout << std::string(pad, ' ') << line << '\n';
}

// ── solid box border helpers ──────────────────────────────────────────────────
std::string repeatText(const std::string& text, int count) {
    std::string result;
    for (int i = 0; i < count; ++i) result += text;
    return result;
}

std::string padRightVisible(const std::string& text, int width) {
    int missing = width - ui::visibleLength(text);
    if (missing <= 0) return text;
    return text + std::string(missing, ' ');
}

std::string centerVisible(const std::string& text, int width) {
    int missing = width - ui::visibleLength(text);
    if (missing <= 0) return text;
    int left = missing / 2;
    int right = missing - left;
    return std::string(left, ' ') + text + std::string(right, ' ');
}

std::size_t utf8Advance(const std::string& text, std::size_t index) {
    unsigned char ch = static_cast<unsigned char>(text[index]);
    if ((ch & 0x80) == 0) return 1;
    if ((ch & 0xE0) == 0xC0 && index + 1 < text.size()) return 2;
    if ((ch & 0xF0) == 0xE0 && index + 2 < text.size()) return 3;
    if ((ch & 0xF8) == 0xF0 && index + 3 < text.size()) return 4;
    return 1;
}

std::string truncateVisible(const std::string& text, int width) {
    if (width <= 0) return "";
    if (ui::visibleLength(text) <= width) return text;

    std::string result;
    int used = 0;
    int target = std::max(0, width - 1);
    for (std::size_t i = 0; i < text.size();) {
        std::size_t advance = utf8Advance(text, i);
        std::string token = text.substr(i, advance);
        int tokenWidth = ui::visibleLength(token);
        if (used + tokenWidth > target) break;
        result += token;
        used += tokenWidth;
        i += advance;
    }
    return result + "…";
}

std::string coloredCell(const std::string& text, int width, const std::string& color = "") {
    std::string value = padRightVisible(truncateVisible(text, width), width);
    std::string result = " ";
    if (!color.empty()) result += color;
    result += value;
    if (!color.empty()) result += C_RESET;
    result += " ";
    return result;
}

std::string twoColumnSep(int w1, int w2, const std::string& left, const std::string& mid,
                         const std::string& right, const std::string& fill) {
    return left + repeatText(fill, w1 + 2) + mid + repeatText(fill, w2 + 2) + right;
}

std::string dataSep(const std::vector<int>& widths, const std::string& left,
                    const std::string& mid, const std::string& right,
                    const std::string& fill) {
    std::string line = left;
    for (int c = 0; c < static_cast<int>(widths.size()); ++c) {
        line += repeatText(fill, widths[c] + 2);
        line += (c + 1 == static_cast<int>(widths.size())) ? right : mid;
    }
    return line;
}

int dataTableWidth(const std::vector<int>& widths) {
    int total = 1;
    for (int width : widths) total += width + 3;
    return total;
}

// ── Menu table (rainbow rows, solid borders, centered) ───────────────────────
void printMenuTable(
    const std::vector<std::pair<std::string, std::string>>& options,
    int selected
) {
    int w1 = 2;
    int w2 = 38;
    for (const auto& option : options) {
        w1 = std::max(w1, ui::visibleLength(option.first));
        w2 = std::max(w2, ui::visibleLength(option.second));
    }
    w1 = std::min(w1, 6);
    w2 = std::min(w2, 64);
    int mergedWidth = w1 + w2 + 5;

    auto colorLine = [](const std::string& s) {
        return std::string(C_CYAN) + s + C_RESET;
    };

    printLineCenter(colorLine("╔" + repeatText("═", mergedWidth) + "╗"));
    printLineCenter(std::string(C_CYAN) + "║" + C_RESET +
                    C_BOLD + C_WHITE + centerVisible("Menu Options", mergedWidth) + C_RESET +
                    std::string(C_CYAN) + "║" + C_RESET);
    printLineCenter(colorLine(twoColumnSep(w1, w2, "╠", "╦", "╣", "═")));

    std::string header = std::string(C_CYAN) + "║" + C_RESET +
                         coloredCell("No", w1, std::string(C_BOLD) + C_YELLOW) +
                         std::string(C_CYAN) + "║" + C_RESET +
                         coloredCell("Options", w2, std::string(C_BOLD) + C_YELLOW) +
                         std::string(C_CYAN) + "║" + C_RESET;
    printLineCenter(header);

    printLineCenter(colorLine(twoColumnSep(w1, w2, "╠", "╬", "╣", "═")));

    for (int i = 0; i < static_cast<int>(options.size()); ++i) {
        bool isSelected = (i == selected);
        std::string numberText = isSelected ? ">" + options[i].first : options[i].first;
        std::string optionColor = isSelected ? std::string(C_BOLD) + C_WHITE : rainbowAnsi(i);
        std::string numberColor = isSelected ? std::string(C_BOLD) + C_WHITE : C_YELLOW;

        std::string row = std::string(C_CYAN) + "║" + C_RESET +
                          coloredCell(numberText, w1, numberColor) +
                          std::string(C_CYAN) + "║" + C_RESET +
                          coloredCell(options[i].second, w2, optionColor) +
                          std::string(C_CYAN) + "║" + C_RESET;
        printLineCenter(row);

        bool last = (i == static_cast<int>(options.size()) - 1);
        if (last) {
            printLineCenter(colorLine(twoColumnSep(w1, w2, "╚", "╩", "╝", "═")));
        } else {
            printLineCenter(colorLine(twoColumnSep(w1, w2, "╟", "╫", "╢", "─")));
        }
    }
    std::cout << std::flush;
}

// ── Data table (rainbow rows, solid borders, centered) ───────────────────────
void printDataTable(
    const std::vector<std::string>& headers,
    const std::vector<std::vector<std::string>>& rows
) {
    int nc = static_cast<int>(headers.size());
    if (nc == 0) return;

    std::vector<int> widths(nc);
    for (int c = 0; c < nc; ++c) {
        widths[c] = std::max(5, ui::visibleLength(headers[c]));
        for (const auto& row : rows) {
            if (c < static_cast<int>(row.size())) {
                widths[c] = std::max(widths[c], ui::visibleLength(row[c]));
            }
        }
        widths[c] = std::min(widths[c], 24);
    }

    int maxTableWidth = std::max(44, ui::terminalWidth() - 4);
    while (dataTableWidth(widths) > maxTableWidth) {
        int widest = -1;
        for (int c = 0; c < nc; ++c) {
            if (widths[c] > 5 && (widest == -1 || widths[c] > widths[widest])) {
                widest = c;
            }
        }
        if (widest == -1) break;
        --widths[widest];
    }

    auto colorSep = [&](const std::string& l, const std::string& m,
                        const std::string& r, const std::string& f) {
        return std::string(C_CYAN) + dataSep(widths, l, m, r, f) + C_RESET;
    };

    printLineCenter(colorSep("╔", "╦", "╗", "═"));

    std::string header = std::string(C_CYAN) + "║" + C_RESET;
    for (int c = 0; c < nc; ++c) {
        header += coloredCell(headers[c], widths[c], std::string(C_BOLD) + C_CYAN) +
                  std::string(C_CYAN) + "║" + C_RESET;
    }
    printLineCenter(header);

    printLineCenter(colorSep("╠", "╬", "╣", "═"));

    for (int r = 0; r < static_cast<int>(rows.size()); ++r) {
        const char* rc2 = rainbowAnsi(r);
        std::string row = std::string(C_CYAN) + "║" + C_RESET;
        for (int c = 0; c < nc; ++c) {
            std::string val = (c < static_cast<int>(rows[r].size())) ? rows[r][c] : "";
            row += coloredCell(val, widths[c], rc2) +
                   std::string(C_CYAN) + "║" + C_RESET;
        }
        printLineCenter(row);

        bool last = (r == static_cast<int>(rows.size()) - 1);
        printLineCenter(last
            ? colorSep("╚", "╩", "╝", "═")
            : colorSep("╟", "╫", "╢", "─"));
    }

    if (rows.empty()) {
        printLineCenter(colorSep("╚", "╩", "╝", "═"));
    }
    std::cout << std::flush;
}

void showLoginLoading(const std::string& username) {
    ui::clearScreen();
    ui::printAnsiShadowTitle("LOGIN", ui::color::brightMagenta);
    printLineCenter(std::string(C_CYAN) + "Authenticating account: " +
                    C_YELLOW + username + C_RESET);
    std::cout << '\n';

    constexpr int barWidth = 36;
    for (int percent = 0; percent <= 100; percent += 4) {
        int filled = (percent * barWidth) / 100;
        std::ostringstream line;
        line << C_CYAN << "Loading " << C_RESET
             << C_MAGENTA << "[" << C_RESET
             << C_GREEN << repeatText("█", filled) << C_RESET
             << C_BLUE << repeatText("░", barWidth - filled) << C_RESET
             << C_MAGENTA << "] " << C_RESET
             << C_YELLOW << std::setw(3) << percent << "%" << C_RESET;

        std::cout << '\r'
                  << ui::leftPadding(ui::visibleLength(line.str()))
                  << line.str()
                  << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(35));
    }

    std::cout << "\n\n";
}

void showExitLoading() {
    ui::clearScreen();
    ui::printAnsiShadowTitle("GOOD BYE", ui::color::brightMagenta);
    printLineCenter(std::string(C_CYAN) + "Closing Worker Management System..." + C_RESET);
    std::cout << '\n';

    constexpr int barWidth = 36;
    for (int percent = 0; percent <= 100; percent += 4) {
        int filled = (percent * barWidth) / 100;
        std::ostringstream line;
        line << C_CYAN << "Exiting " << C_RESET
             << C_MAGENTA << "[" << C_RESET
             << C_GREEN << repeatText("█", filled) << C_RESET
             << C_BLUE << repeatText("░", barWidth - filled) << C_RESET
             << C_MAGENTA << "] " << C_RESET
             << C_YELLOW << std::setw(3) << percent << "%" << C_RESET;

        std::cout << '\r'
                  << ui::leftPadding(ui::visibleLength(line.str()))
                  << line.str()
                  << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(35));
    }

    std::cout << "\n\n";
    ui::printSuccess("Thank you for using Worker Management System. Goodbye!");
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
}

// ── Arrow-key menu ─────────────────────────────────────────────────────────────
int selectFromMenu(
    const std::string& title,
    const std::vector<std::pair<std::string, std::string>>& options,
    bool /*unused*/ = true
) {
    int total = static_cast<int>(options.size());
    int selected = 0;

    auto renderBody = [&]() {
        std::cout << "\033[u\033[J\033[?25l";
        std::cout << '\n';
        printMenuTable(options, selected);
        std::cout << '\n';
        std::string quickHint = (total == 10)
            ? "[ 0-9 ] Quick"
            : "[ 1-" + std::to_string(total) + " ] Quick";
        printLineCenter(std::string(C_MAGENTA) + "▼ " + C_CYAN + "System Ready" + C_MAGENTA + " ▼" + C_RESET);
        printLineCenter(std::string(C_CYAN) + "[ UP/DOWN ] Select   [ ENTER ] OK   " +
                        quickHint + C_RESET);
        std::cout << '\n' << std::flush;
    };

    auto render = [&]() {
        ui::clearScreen();
        ui::printAnsiShadowTitle(title, ui::color::brightMagenta);
        std::cout << "\033[s";
        renderBody();
    };

    render();

    while (true) {
        int key = ui::readKey();
        if (key == ui::key::UP) {
            selected = (selected - 1 + total) % total;
            renderBody();
        } else if (key == ui::key::DOWN) {
            selected = (selected + 1) % total;
            renderBody();
        } else if (key == ui::key::ENTER) {
            std::cout << "\033[?25h" << std::flush;
            return selected + 1;
        } else if (key >= '1' && key <= '9') {
            int choice = key - '0';
            if (choice >= 1 && choice <= total) {
                std::cout << "\033[?25h" << std::flush;
                return choice;
            }
        } else if (key == '0' && total >= 10) {
            std::cout << "\033[?25h" << std::flush;
            return 10;
        }
    }
}

// ── Show worker list ──────────────────────────────────────────────────────────
void showWorkerTable(const std::vector<Worker>& workers) {
    std::vector<std::string> headers = {"ID","Name","Gender","Age","Position","Department","Salary","Phone","Address"};
    std::vector<std::vector<std::string>> rows;
    for (const auto& w : workers)
        rows.push_back({w.id, w.name, w.gender, std::to_string(w.age),
                        w.position, w.department, ui::money(w.salary), w.phone, w.address});
    printDataTable(headers, rows);
}

// ── Show single worker ────────────────────────────────────────────────────────
void showSingleWorker(const Worker& w) {
    std::vector<std::string> headers = {"Field", "Value"};
    std::vector<std::vector<std::string>> rows = {
        {"ID",         w.id},
        {"Name",       w.name},
        {"Gender",     w.gender},
        {"Age",        std::to_string(w.age)},
        {"Position",   w.position},
        {"Department", w.department},
        {"Salary",     ui::money(w.salary)},
        {"Phone",      w.phone},
        {"Address",    w.address}
    };
    printDataTable(headers, rows);
}

// ── Show attendance ───────────────────────────────────────────────────────────
void showAttendanceTable(const std::vector<AttendanceRecord>& records) {
    std::vector<std::string> headers = {"Worker ID","Date","Status","Note"};
    std::vector<std::vector<std::string>> rows;
    for (const auto& r : records)
        rows.push_back({r.workerId, r.date, r.status, r.note});
    printDataTable(headers, rows);
}

// ── Show tasks ────────────────────────────────────────────────────────────────
void showTaskTable(const std::vector<TaskRecord>& tasks) {
    std::vector<std::string> headers = {"Task ID","Worker ID","Task Name","Deadline","Status"};
    std::vector<std::vector<std::string>> rows;
    for (const auto& t : tasks)
        rows.push_back({t.taskId, t.workerId, t.taskName, t.deadline, t.status});
    printDataTable(headers, rows);
}

// ── Show report ───────────────────────────────────────────────────────────────
void showReportTable(const WorkerService& service) {
    const auto& wks  = service.getWorkers();
    const auto& att  = service.getAttendance();
    const auto& tsks = service.getTasks();
    double totalSal = 0; for (const auto& w : wks) totalSal += w.salary;
    int present = 0, absent = 0, pending = 0, completed = 0;
    for (const auto& r : att) {
        auto s = ui::toLower(r.status);
        if (s == "present") ++present;
        if (s == "absent") ++absent;
    }
    for (const auto& t : tsks) {
        auto s = ui::toLower(t.status);
        if (s == "completed" || s == "done") ++completed; else ++pending;
    }
    std::vector<std::string> headers = {"Report Item", "Value"};
    std::vector<std::vector<std::string>> rows = {
        {"Total Workers",        std::to_string(wks.size())},
        {"Total Monthly Salary", ui::money(totalSal)},
        {"Present Records",      std::to_string(present)},
        {"Absent Records",       std::to_string(absent)},
        {"Total Tasks",          std::to_string(tsks.size())},
        {"Pending Tasks",        std::to_string(pending)},
        {"Completed Tasks",      std::to_string(completed)}
    };
    printDataTable(headers, rows);
}

// ── Helpers ───────────────────────────────────────────────────────────────────
std::string askStatus() {
    return [](int c) -> std::string {
        switch(c) { case 1: return "Present"; case 2: return "Absent";
                    case 3: return "Late";    default: return "Leave"; }
    }(selectFromMenu("Attendance Status", {
        {"1","✅ [v]  Present"},{"2","❌ [x]  Absent"},{"3","⚠️ [!]  Late"},{"4","🌴 [~]  Leave"}
    }));
}

std::string askTaskStatus() {
    return [](int c) -> std::string {
        switch(c) { case 1: return "Pending";    case 2: return "In Progress";
                    case 3: return "Completed";  default: return "Blocked"; }
    }(selectFromMenu("Task Status", {
        {"1","⏳ [.]  Pending"},{"2","🚧 [>]  In Progress"},{"3","✅ [v]  Completed"},{"4","⛔ [x]  Blocked"}
    }));
}

std::string inputRequiredText(const std::string& prompt, const std::string& fieldName) {
    while (true) {
        std::string value = ui::inputLine(prompt);
        if (!value.empty()) return value;
        ui::printError(fieldName + " cannot be empty. Please try again.");
    }
}

std::string inputGender() {
    while (true) {
        std::string gender = ui::inputLine("Gender (Male/Female): ");
        std::string lower = ui::toLower(gender);
        if (lower == "male" || lower == "female") {
            return lower == "male" ? "Male" : "Female";
        }
        ui::printError("Gender must be Male or Female. Please try again.");
    }
}

bool isValidPhone(const std::string& phone) {
    int digits = 0;
    for (unsigned char ch : phone) {
        if (std::isdigit(ch)) {
            ++digits;
        } else if (ch != '+' && ch != '-' && ch != ' ' && ch != '(' && ch != ')') {
            return false;
        }
    }
    return digits >= 6 && digits <= 20;
}

std::string inputPhone() {
    while (true) {
        std::string phone = ui::inputLine("Phone: ");
        if (isValidPhone(phone)) return phone;
        ui::printError("Phone must contain 6-20 digits and only +, -, spaces, or parentheses.");
    }
}

Worker readWorkerForm(const std::string& id) {
    Worker w;
    w.id         = id;
    w.name       = inputRequiredText("Name: ", "Name");
    w.gender     = inputGender();
    w.age        = ui::inputInt("Age: ", 15, 100);
    w.position   = inputRequiredText("Position: ", "Position");
    w.department = inputRequiredText("Department: ", "Department");
    w.salary     = ui::inputDouble("Salary: ", 0, 1000000);
    w.phone      = inputPhone();
    w.address    = inputRequiredText("Address: ", "Address");
    return w;
}

} // anonymous namespace

// =============================================================================
//  Menu class implementation
// =============================================================================

Menu::Menu(AuthService& authService, WorkerService& workerService)
    : auth(authService), workers(workerService) {}

void Menu::run() {
    bool running = true;
    while (running) {
        int choice = selectFromMenu("MAIN MENU", {
            {"1", "🔐 Login"},
            {"2", "📝 Register"},
            {"3", "👀 Continue as Guest"},
            {"4", "ℹ️  About System"},
            {"5", "📊 View Public Report"},
            {"6", "🚪 Exit"}
        }, false);
        switch (choice) {
            case 1: login(); break;
            case 2: registerAccount(); break;
            case 3: guestDashboard(); break;
            case 4: aboutSystem(); break;
            case 5: viewReports(); break;
            case 6:
                showExitLoading();
                running = false;
                break;
        }
    }
}

void Menu::login() {
    ui::clearScreen();
    ui::printSectionTitle("LOGIN ACCOUNT", "🔐");
    std::string username = ui::inputLine("Username: ");
    std::string password = ui::inputLine("Password: ");

    auto user = auth.login(username, password);
    if (!user.has_value()) {
        ui::printError("Invalid username or password.");
        ui::pause();
        return;
    }

    showLoginLoading(user->username);
    ui::printSuccess("Login successful. Welcome, " + user->username + "!");
    ui::pause();

    std::string role = ui::toLower(user->role);
    if      (role == "admin")   adminDashboard(*user);
    else if (role == "manager") managerDashboard(*user);
    else if (role == "worker")  workerDashboard(*user);
    else {
        ui::printError("Unknown role: " + user->role);
        ui::pause();
    }
}

void Menu::registerAccount() {
    ui::clearScreen();
    ui::printSectionTitle("REGISTER ACCOUNT", "📝");

    User user;
    user.username = ui::inputLine("New username: ");
    user.password = ui::inputLine("New password: ");

    if (user.username.empty() || user.password.empty()) {
        ui::printError("Username and password cannot be empty.");
        ui::pause();
        return;
    }

    int roleChoice = selectFromMenu("Choose Role", {
        {"1", "👷 Worker"},
        {"2", "🧑‍💼 Manager"},
        {"3", "🛡️  Admin"}
    });
    if (roleChoice == 1) {
        user.role = "worker";

        // Show existing workers so user can pick a valid ID
        const auto& allWorkers = workers.getWorkers();
        if (allWorkers.empty()) {
            ui::printError("No workers exist yet. Ask Admin to add workers first.");
            ui::pause();
            return;
        }

        ui::printInfo("Available Workers — pick an ID to connect your account:");
        {
            std::vector<std::string> wh = {"ID","Name","Position","Department"};
            std::vector<std::vector<std::string>> wr;
            for (const auto& w : allWorkers)
                wr.push_back({w.id, w.name, w.position, w.department});
            printDataTable(wh, wr);
        }

        // Retry loop until valid ID entered
        while (true) {
            user.workerId = ui::inputLine("Enter Worker ID to connect (e.g. W001): ");
            if (workers.findWorker(user.workerId) != nullptr) break;
            ui::printError("Worker ID \"" + user.workerId + "\" not found. Please try again.");
        }

    } else if (roleChoice == 2) {
        user.role = "manager";
    } else {
        user.role = "admin";
    }

    if (auth.registerUser(user)) {
        ui::printSuccess("Account registered and saved to users.xlsx.");

        // Show registration summary
        {
            std::vector<std::string> sh = {"Field","Value"};
            std::vector<std::vector<std::string>> sr = {
                {"Username", user.username},
                {"Password", std::string(user.password.size(), '*')},
                {"Role",     user.role}
            };
            if (!user.workerId.empty()) {
                const Worker* ww = workers.findWorker(user.workerId);
                sr.push_back({"Worker ID",   user.workerId});
                sr.push_back({"Worker Name", ww ? ww->name : "-"});
            }
            printDataTable(sh, sr);
        }
    } else {
        ui::printError("Username already exists. Please choose a different username.");
    }
    ui::pause();
}

void Menu::aboutSystem() {
    ui::clearScreen();
    ui::printSectionTitle("ABOUT SYSTEM", "ℹ️");

    printDataTable({"Topic","Description"}, {
        {"Project Name", "Worker Management System"},
        {"Language",     "C++17 with OOP concept"},
        {"Build Tool",   "Professional CMake project"},
        {"Storage",      "Real Excel .xlsx files using xlnt"},
        {"Terminal UI",  "tabulate, borders, colors, centered output"},
        {"Roles",        "Admin, Manager, Worker, Guest"},
        {"Goal",         "Manage workers, attendance, salary, tasks"}
    });
    ui::pause();
}

void Menu::adminDashboard(const User&) {
    bool active = true;
    while (active) {
        int choice = selectFromMenu("ADMIN DASHBOARD", {
            {"1", "➕ Add Worker"},
            {"2", "📋 View Workers"},
            {"3", "🔀 Sort Workers"},
            {"4", "🔎 Search Worker"},
            {"5", "✏️  Update Worker"},
            {"6", "🗑️  Delete Worker"},
            {"7", "🕘 Manage Attendance"},
            {"8", "💰 Manage Salary"},
            {"9", "📊 View Reports"},
            {"0", "🚪 Logout"}
        }, false);
        switch (choice) {
            case 1: addWorker(); break;
            case 2: viewWorkers(); break;
            case 3: sortWorkers(); break;
            case 4: searchWorker(); break;
            case 5: updateWorker(); break;
            case 6: deleteWorker(); break;
            case 7: manageAttendance(); break;
            case 8: manageSalary(); break;
            case 9: viewReports(); break;
            case 10: active = false; break;
        }
    }
}

void Menu::managerDashboard(const User&) {
    bool active = true;
    while (active) {
        int choice = selectFromMenu("MANAGER DASHBOARD", {
            {"1", "📋 View Workers"},
            {"2", "🔀 Sort Workers"},
            {"3", "🔎 Search Worker"},
            {"4", "🕘 Mark Attendance"},
            {"5", "📌 Assign Task"},
            {"6", "🧾 View Tasks"},
            {"7", "📊 View Reports"},
            {"8", "🚪 Logout"}
        }, false);
        switch (choice) {
            case 1: viewWorkers(); break;
            case 2: sortWorkers(); break;
            case 3: searchWorker(); break;
            case 4: manageAttendance(); break;
            case 5: assignTask(); break;
            case 6: viewTasks(); break;
            case 7: viewReports(); break;
            case 8: active = false; break;
        }
    }
}

void Menu::workerDashboard(const User& user) {
    bool active = true;
    while (active) {
        int choice = selectFromMenu("WORKER DASHBOARD", {
            {"1", "👤 View My Profile"},
            {"2", "🕘 View My Attendance"},
            {"3", "💰 View My Salary"},
            {"4", "📋 View My Tasks"},
            {"5", "✅ Update Task Status"},
            {"6", "🚪 Logout"}
        }, false);
        switch (choice) {
            case 1: viewMyProfile(user); break;
            case 2: viewMyAttendance(user); break;
            case 3: viewMySalary(user); break;
            case 4: viewMyTasks(user); break;
            case 5: updateMyTaskStatus(user); break;
            case 6: active = false; break;
        }
    }
}

void Menu::guestDashboard() {
    bool active = true;
    while (active) {
        int choice = selectFromMenu("GUEST DASHBOARD", {
            {"1", "ℹ️  About System"},
            {"2", "📊 View Public Report"},
            {"3", "↩️  Back to Main Menu"}
        }, false);
        switch (choice) {
            case 1: aboutSystem(); break;
            case 2: viewReports(); break;
            case 3: active = false; break;
        }
    }
}

void Menu::addWorker() {
    ui::clearScreen();
    ui::printSectionTitle("ADD WORKER", "➕");
    std::string newId = workers.nextWorkerId();
    ui::printInfo("Auto-generated Worker ID: " + newId);
    Worker worker = readWorkerForm(newId);

    if (workers.addWorker(worker)) {
        ui::printSuccess("Worker saved to workers.xlsx.");
        showSingleWorker(worker);
    } else {
        ui::printError("Worker ID already exists.");
    }
    ui::pause();
}

void Menu::viewWorkers() {
    ui::clearScreen();
    ui::printSectionTitle("VIEW ALL WORKERS", "📋");
    const auto& allWorkers = workers.getWorkers();
    if (allWorkers.empty()) ui::printWarning("No workers found.");
    else showWorkerTable(allWorkers);
    ui::pause();
}

void Menu::sortWorkers() {
    ui::clearScreen();
    ui::printSectionTitle("SORT WORKERS", "🔀");

    std::vector<Worker> sorted = workers.getWorkers();
    if (sorted.empty()) {
        ui::printWarning("No workers found.");
        ui::pause();
        return;
    }

    int mode = selectFromMenu("Sort Workers", {
        {"1", "🔤 Name A-Z"},
        {"2", "🔡 Name Z-A"},
        {"3", "💵 Salary Low to High"},
        {"4", "💰 Salary High to Low"}
    });

    std::string label;
    switch (mode) {
        case 1:
            label = "Name A-Z";
            std::stable_sort(sorted.begin(), sorted.end(), [](const Worker& a, const Worker& b) {
                std::string an = ui::toLower(a.name);
                std::string bn = ui::toLower(b.name);
                if (an != bn) return an < bn;
                return ui::toLower(a.id) < ui::toLower(b.id);
            });
            break;
        case 2:
            label = "Name Z-A";
            std::stable_sort(sorted.begin(), sorted.end(), [](const Worker& a, const Worker& b) {
                std::string an = ui::toLower(a.name);
                std::string bn = ui::toLower(b.name);
                if (an != bn) return an > bn;
                return ui::toLower(a.id) < ui::toLower(b.id);
            });
            break;
        case 3:
            label = "Salary Low to High";
            std::stable_sort(sorted.begin(), sorted.end(), [](const Worker& a, const Worker& b) {
                if (a.salary != b.salary) return a.salary < b.salary;
                return ui::toLower(a.name) < ui::toLower(b.name);
            });
            break;
        case 4:
            label = "Salary High to Low";
            std::stable_sort(sorted.begin(), sorted.end(), [](const Worker& a, const Worker& b) {
                if (a.salary != b.salary) return a.salary > b.salary;
                return ui::toLower(a.name) < ui::toLower(b.name);
            });
            break;
    }

    ui::clearScreen();
    ui::printSectionTitle("SORTED WORKERS", "🔀");
    ui::printSuccess("Sorted by " + label + ".");
    showWorkerTable(sorted);
    ui::pause();
}

void Menu::searchWorker() {
    ui::clearScreen();
    ui::printSectionTitle("SEARCH WORKER", "🔎");

    int field = selectFromMenu("Search By", {
        {"1", "🆔 Worker ID"},
        {"2", "👤 Name"},
        {"3", "🏢 Department"},
        {"4", "💼 Position"},
        {"5", "💰 Salary"},
        {"6", "⚧️  Gender"}
    });

    std::vector<Worker> results;

    if (field == 5) {
        // ── Salary sub-menu ───────────────────────────────────────────────────
        ui::clearScreen();
        ui::printSectionTitle("SEARCH BY SALARY", "💰");

        int mode = selectFromMenu("Salary Filter", {
            {"1", "💯 Exact salary (e.g. 500 = only $500.00)"},
            {"2", "📈 Greater or equal (salary >= amount)"},
            {"3", "📉 Less or equal (salary <= amount)"},
            {"4", "📊 Salary range (min to max)"}
        });
        double value    = ui::inputDouble("Enter salary amount: ", 0, 9999999);
        double maxValue = 0;

        if (mode == 4) {
            maxValue = ui::inputDouble("Enter max salary: ", value, 9999999);
        }

        results = workers.searchBySalary(mode, value, maxValue);

        // ── show salary summary table ─────────────────────────────────────────
        {
            std::string modeLabel;
            switch (mode) {
                case 1: modeLabel = "= "  + ui::money(value); break;
                case 2: modeLabel = ">= " + ui::money(value); break;
                case 3: modeLabel = "<= " + ui::money(value); break;
                case 4: modeLabel = ui::money(value) + " - " + ui::money(maxValue); break;
            }

            double total = 0;
            for (const auto& w : results) total += w.salary;
            printDataTable({"Salary Filter","Workers Found","Total Salary"},
                {{modeLabel, std::to_string(results.size())+" worker(s)", ui::money(total)}});
        }

    } else {
        // ── all other fields ──────────────────────────────────────────────────
        std::string prompt;
        switch (field) {
            case 1: prompt = "Enter Worker ID keyword: ";  break;
            case 2: prompt = "Enter Name keyword: ";       break;
            case 3: prompt = "Enter Department keyword: "; break;
            case 4: prompt = "Enter Position keyword: ";   break;
            case 6: prompt = "Enter Gender (Male/Female): "; break;
            default: prompt = "Enter keyword: ";
        }

        std::string keyword = ui::inputLine(prompt);
        if (keyword.empty()) {
            ui::printWarning("Search keyword cannot be empty.");
            ui::pause();
            return;
        }
        results = workers.searchWorkers(field, keyword);
    }

    if (results.empty()) {
        ui::printError("No workers found matching your search.");
    } else {
        ui::printSuccess("Found " + std::to_string(results.size()) + " worker(s):");
        showWorkerTable(results);
    }
    ui::pause();
}

void Menu::updateWorker() {
    ui::clearScreen();
    ui::printSectionTitle("UPDATE WORKER", "✏️");
    std::string id = ui::inputLine("Enter Worker ID to update: ");
    const Worker* oldWorker = workers.findWorker(id);
    if (oldWorker == nullptr) {
        ui::printError("Worker not found.");
        ui::pause();
        return;
    }

    ui::printInfo("Old data:");
    showSingleWorker(*oldWorker);
    ui::printInfo("Enter new data:");
    Worker updated = readWorkerForm(oldWorker->id);
    if (workers.updateWorker(id, updated)) {
        ui::printSuccess("Worker updated in workers.xlsx.");
        showSingleWorker(updated);
    } else {
        ui::printError("Update failed.");
    }
    ui::pause();
}

void Menu::deleteWorker() {
    ui::clearScreen();
    ui::printSectionTitle("DELETE WORKER", "🗑️");
    std::string id = ui::inputLine("Enter Worker ID to delete: ");
    const Worker* worker = workers.findWorker(id);
    if (worker == nullptr) {
        ui::printError("Worker not found.");
        ui::pause();
        return;
    }
    showSingleWorker(*worker);
    std::string confirm = ui::inputLine("Type YES to delete this worker: ");
    if (confirm == "YES") {
        if (workers.deleteWorker(id)) ui::printSuccess("Worker deleted from Excel storage.");
        else ui::printError("Delete failed.");
    } else {
        ui::printWarning("Delete cancelled.");
    }
    ui::pause();
}

void Menu::manageAttendance() {
    ui::clearScreen();
    ui::printSectionTitle("MANAGE ATTENDANCE", "🕘");
    std::string id = ui::inputLine("Enter Worker ID: ");
    if (workers.findWorker(id) == nullptr) {
        ui::printError("Worker not found.");
        ui::pause();
        return;
    }

    AttendanceRecord record;
    record.workerId = id;
    record.date = ui::inputLine("Date YYYY-MM-DD, empty = today: ");
    if (record.date.empty()) record.date = ui::todayDate();
    record.status = askStatus();
    record.note   = ui::inputLine("Note: ");
    workers.markAttendance(record);

    ui::printSuccess("Attendance saved to attendance.xlsx.");
    showAttendanceTable(workers.attendanceForWorker(id));
    ui::pause();
}

void Menu::manageSalary() {
    ui::clearScreen();
    ui::printSectionTitle("MANAGE SALARY", "💰");
    std::string id = ui::inputLine("Enter Worker ID: ");
    const Worker* worker = workers.findWorker(id);
    if (worker == nullptr) {
        ui::printError("Worker not found.");
        ui::pause();
        return;
    }
    showSingleWorker(*worker);
    double newSalary = ui::inputDouble("Enter new salary: ", 0, 1000000);
    if (workers.updateSalary(id, newSalary)) {
        ui::printSuccess("Salary updated in workers.xlsx.");
    } else {
        ui::printError("Salary update failed.");
    }
    ui::pause();
}

void Menu::assignTask() {
    ui::clearScreen();
    ui::printSectionTitle("ASSIGN TASK", "📌");
    std::string workerId = ui::inputLine("Enter Worker ID: ");
    if (workers.findWorker(workerId) == nullptr) {
        ui::printError("Worker not found.");
        ui::pause();
        return;
    }

    TaskRecord task;
    task.taskId   = workers.nextTaskId();
    task.workerId = workerId;
    task.taskName = ui::inputLine("Task name: ");
    task.deadline = ui::inputLine("Deadline YYYY-MM-DD: ");
    if (task.deadline.empty()) task.deadline = ui::todayDate();
    task.status = "Pending";
    workers.assignTask(task);

    ui::printSuccess("Task saved to tasks.xlsx. Task ID: " + task.taskId);
    showTaskTable(workers.tasksForWorker(workerId));
    ui::pause();
}

void Menu::viewTasks() {
    ui::clearScreen();
    ui::printSectionTitle("VIEW TASKS", "🧾");
    if (workers.getTasks().empty()) ui::printWarning("No tasks found.");
    else showTaskTable(workers.getTasks());
    ui::pause();
}

void Menu::viewReports() {
    ui::clearScreen();
    ui::printSectionTitle("SYSTEM REPORT", "📊");
    showReportTable(workers);
    ui::pause();
}

void Menu::viewMyProfile(const User& user) {
    ui::clearScreen();
    ui::printSectionTitle("MY PROFILE", "👤");
    const Worker* worker = workers.findWorker(user.workerId);
    if (worker == nullptr) ui::printError("Your account is not connected to a valid Worker ID.");
    else showSingleWorker(*worker);
    ui::pause();
}

void Menu::viewMyAttendance(const User& user) {
    ui::clearScreen();
    ui::printSectionTitle("MY ATTENDANCE", "🕘");
    auto records = workers.attendanceForWorker(user.workerId);
    if (records.empty()) ui::printWarning("No attendance records found.");
    else showAttendanceTable(records);
    ui::pause();
}

void Menu::viewMySalary(const User& user) {
    ui::clearScreen();
    ui::printSectionTitle("MY SALARY", "💰");
    const Worker* worker = workers.findWorker(user.workerId);
    if (worker == nullptr) {
        ui::printError("Your account is not connected to a valid Worker ID.");
    } else {
        printDataTable({"Worker ID","Name","Position","Department","Salary"},
            {{worker->id, worker->name, worker->position, worker->department, ui::money(worker->salary)}});
    }
    ui::pause();
}

void Menu::viewMyTasks(const User& user) {
    ui::clearScreen();
    ui::printSectionTitle("MY TASKS", "📋");
    auto myTasks = workers.tasksForWorker(user.workerId);
    if (myTasks.empty()) ui::printWarning("No tasks found.");
    else showTaskTable(myTasks);
    ui::pause();
}

void Menu::updateMyTaskStatus(const User& user) {
    ui::clearScreen();
    ui::printSectionTitle("UPDATE MY TASK STATUS", "✅");
    auto myTasks = workers.tasksForWorker(user.workerId);
    if (myTasks.empty()) {
        ui::printWarning("No tasks found.");
        ui::pause();
        return;
    }
    showTaskTable(myTasks);
    std::string taskId = ui::inputLine("Enter Task ID: ");
    std::string status = askTaskStatus();
    if (workers.updateTaskStatus(taskId, user.workerId, status)) {
        ui::printSuccess("Task status updated in tasks.xlsx.");
    } else {
        ui::printError("Task ID not found for your account.");
    }
    ui::pause();
}
