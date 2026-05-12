#include "ExcelDatabase.hpp"

#include "Utils.hpp"

#include <xlnt/xlnt.hpp>

#include <iomanip>
#include <iostream>
#include <sstream>

namespace {
std::string ref(const std::string& column, std::uint32_t row) {
    return column + std::to_string(row);
}

std::string readCell(xlnt::worksheet& ws, const std::string& column, std::uint32_t row) {
    return ui::trim(ws.cell(ref(column, row)).to_string());
}

void writeHeader(xlnt::worksheet& ws, const std::vector<std::string>& headers) {
    const std::vector<std::string> columns = {"A","B","C","D","E","F","G","H","I","J","K"};
    for (std::size_t i = 0; i < headers.size(); ++i) {
        ws.cell(ref(columns.at(i), 1)).value(headers.at(i));
    }
}

void saveWorkbook(const std::filesystem::path& filePath, xlnt::workbook& wb) {
    std::filesystem::create_directories(filePath.parent_path());
    wb.save(filePath.string());
}

int toInt(const std::string& value) {
    try { return std::stoi(value); } catch (...) { return 0; }
}

double toDouble(const std::string& value) {
    try { return std::stod(value); } catch (...) { return 0.0; }
}

// ── safe load: if xlnt fails (e.g. modern Excel slicerStyles), delete + recreate ──
bool safeLoad(xlnt::workbook& wb, const std::filesystem::path& filePath) {
    try {
        wb.load(filePath.string());
        return true;
    } catch (const std::exception& e) {
        std::cerr << "⚠️  Warning: Could not read \""
                  << filePath.filename().string()
                  << "\" (" << e.what() << ")\n"
                  << "   → Deleting corrupted file and recreating with defaults...\n";
        std::filesystem::remove(filePath);
        return false;
    } catch (...) {
        std::cerr << "⚠️  Warning: Unknown error reading \""
                  << filePath.filename().string()
                  << "\"\n   → Deleting corrupted file and recreating with defaults...\n";
        std::filesystem::remove(filePath);
        return false;
    }
}
} // namespace

ExcelDatabase::ExcelDatabase()
    : dataDir(ui::dataDirectory()),
      workersFile(dataDir / "workers.xlsx"),
      usersFile(dataDir / "users.xlsx"),
      attendanceFile(dataDir / "attendance.xlsx"),
      tasksFile(dataDir / "tasks.xlsx") {
    ensureFiles();
}

void ExcelDatabase::ensureFiles() const {
    std::filesystem::create_directories(dataDir);

    if (!std::filesystem::exists(workersFile)) {
        std::vector<Worker> sample{
            {"W001", "Dara",   "Male",   22, "Developer", "IT",       550.0, "012345678", "Phnom Penh"},
            {"W002", "Sophea", "Female", 24, "Designer",  "Creative", 480.0, "098765432", "Siem Reap"}
        };
        saveWorkers(sample);
    }

    if (!std::filesystem::exists(usersFile)) {
        std::vector<User> defaults{
            {"admin",   "admin123",   "admin",   ""},
            {"manager", "manager123", "manager", ""},
            {"worker",  "worker123",  "worker",  "W001"}
        };
        saveUsers(defaults);
    }

    if (!std::filesystem::exists(attendanceFile)) {
        std::vector<AttendanceRecord> defaults{
            {"W001", ui::todayDate(), "Present", "Default sample"},
            {"W002", ui::todayDate(), "Absent",  "Default sample"}
        };
        saveAttendance(defaults);
    }

    if (!std::filesystem::exists(tasksFile)) {
        std::vector<TaskRecord> defaults{
            {"T001", "W001", "Prepare daily IT report", ui::todayDate(), "Pending"},
            {"T002", "W002", "Design worker card UI",   ui::todayDate(), "In Progress"}
        };
        saveTasks(defaults);
    }
}

// =============================================================================
//  WORKERS
// =============================================================================
std::vector<Worker> ExcelDatabase::loadWorkers() const {
    std::vector<Worker> workers;

    // retry once: if load fails the file is deleted by safeLoad, ensureFiles recreates it
    for (int attempt = 0; attempt < 2; ++attempt) {
        ensureFiles();
        xlnt::workbook wb;
        if (!safeLoad(wb, workersFile)) {
            ensureFiles(); // recreate default file
            continue;
        }
        auto ws = wb.active_sheet();
        auto lastRow = static_cast<std::uint32_t>(ws.highest_row());
        for (std::uint32_t row = 2; row <= lastRow; ++row) {
            Worker w;
            w.id         = readCell(ws, "A", row); if (w.id.empty()) continue;
            w.name       = readCell(ws, "B", row);
            w.gender     = readCell(ws, "C", row);
            w.age        = toInt(readCell(ws, "D", row));
            w.position   = readCell(ws, "E", row);
            w.department = readCell(ws, "F", row);
            w.salary     = toDouble(readCell(ws, "G", row));
            w.phone      = readCell(ws, "H", row);
            w.address    = readCell(ws, "I", row);
            workers.push_back(w);
        }
        break;
    }
    return workers;
}

void ExcelDatabase::saveWorkers(const std::vector<Worker>& workers) const {
    xlnt::workbook wb;
    auto ws = wb.active_sheet();
    ws.title("Workers");
    writeHeader(ws, {"ID","Name","Gender","Age","Position","Department","Salary","Phone","Address"});

    std::uint32_t row = 2;
    for (const auto& w : workers) {
        ws.cell(ref("A", row)).value(w.id);
        ws.cell(ref("B", row)).value(w.name);
        ws.cell(ref("C", row)).value(w.gender);
        ws.cell(ref("D", row)).value(w.age);
        ws.cell(ref("E", row)).value(w.position);
        ws.cell(ref("F", row)).value(w.department);
        ws.cell(ref("G", row)).value(w.salary);
        ws.cell(ref("H", row)).value(w.phone);
        ws.cell(ref("I", row)).value(w.address);
        ++row;
    }
    saveWorkbook(workersFile, wb);
}

// =============================================================================
//  USERS
// =============================================================================
std::vector<User> ExcelDatabase::loadUsers() const {
    std::vector<User> users;

    for (int attempt = 0; attempt < 2; ++attempt) {
        ensureFiles();
        xlnt::workbook wb;
        if (!safeLoad(wb, usersFile)) {
            ensureFiles();
            continue;
        }
        auto ws = wb.active_sheet();
        auto lastRow = static_cast<std::uint32_t>(ws.highest_row());
        for (std::uint32_t row = 2; row <= lastRow; ++row) {
            User u;
            u.username = readCell(ws, "A", row); if (u.username.empty()) continue;
            u.password = readCell(ws, "B", row);
            u.role     = ui::toLower(readCell(ws, "C", row));
            u.workerId = readCell(ws, "D", row);
            users.push_back(u);
        }
        break;
    }
    return users;
}

void ExcelDatabase::saveUsers(const std::vector<User>& users) const {
    xlnt::workbook wb;
    auto ws = wb.active_sheet();
    ws.title("Users");
    writeHeader(ws, {"Username","Password","Role","WorkerID"});

    std::uint32_t row = 2;
    for (const auto& u : users) {
        ws.cell(ref("A", row)).value(u.username);
        ws.cell(ref("B", row)).value(u.password);
        ws.cell(ref("C", row)).value(u.role);
        ws.cell(ref("D", row)).value(u.workerId);
        ++row;
    }
    saveWorkbook(usersFile, wb);
}

// =============================================================================
//  ATTENDANCE
// =============================================================================
std::vector<AttendanceRecord> ExcelDatabase::loadAttendance() const {
    std::vector<AttendanceRecord> records;

    for (int attempt = 0; attempt < 2; ++attempt) {
        ensureFiles();
        xlnt::workbook wb;
        if (!safeLoad(wb, attendanceFile)) {
            ensureFiles();
            continue;
        }
        auto ws = wb.active_sheet();
        auto lastRow = static_cast<std::uint32_t>(ws.highest_row());
        for (std::uint32_t row = 2; row <= lastRow; ++row) {
            AttendanceRecord r;
            r.workerId = readCell(ws, "A", row); if (r.workerId.empty()) continue;
            r.date     = readCell(ws, "B", row);
            r.status   = readCell(ws, "C", row);
            r.note     = readCell(ws, "D", row);
            records.push_back(r);
        }
        break;
    }
    return records;
}

void ExcelDatabase::saveAttendance(const std::vector<AttendanceRecord>& records) const {
    xlnt::workbook wb;
    auto ws = wb.active_sheet();
    ws.title("Attendance");
    writeHeader(ws, {"WorkerID","Date","Status","Note"});

    std::uint32_t row = 2;
    for (const auto& r : records) {
        ws.cell(ref("A", row)).value(r.workerId);
        ws.cell(ref("B", row)).value(r.date);
        ws.cell(ref("C", row)).value(r.status);
        ws.cell(ref("D", row)).value(r.note);
        ++row;
    }
    saveWorkbook(attendanceFile, wb);
}

// =============================================================================
//  TASKS
// =============================================================================
std::vector<TaskRecord> ExcelDatabase::loadTasks() const {
    std::vector<TaskRecord> tasks;

    for (int attempt = 0; attempt < 2; ++attempt) {
        ensureFiles();
        xlnt::workbook wb;
        if (!safeLoad(wb, tasksFile)) {
            ensureFiles();
            continue;
        }
        auto ws = wb.active_sheet();
        auto lastRow = static_cast<std::uint32_t>(ws.highest_row());
        for (std::uint32_t row = 2; row <= lastRow; ++row) {
            TaskRecord t;
            t.taskId   = readCell(ws, "A", row); if (t.taskId.empty()) continue;
            t.workerId = readCell(ws, "B", row);
            t.taskName = readCell(ws, "C", row);
            t.deadline = readCell(ws, "D", row);
            t.status   = readCell(ws, "E", row);
            tasks.push_back(t);
        }
        break;
    }
    return tasks;
}

void ExcelDatabase::saveTasks(const std::vector<TaskRecord>& tasks) const {
    xlnt::workbook wb;
    auto ws = wb.active_sheet();
    ws.title("Tasks");
    writeHeader(ws, {"TaskID","WorkerID","TaskName","Deadline","Status"});

    std::uint32_t row = 2;
    for (const auto& t : tasks) {
        ws.cell(ref("A", row)).value(t.taskId);
        ws.cell(ref("B", row)).value(t.workerId);
        ws.cell(ref("C", row)).value(t.taskName);
        ws.cell(ref("D", row)).value(t.deadline);
        ws.cell(ref("E", row)).value(t.status);
        ++row;
    }
    saveWorkbook(tasksFile, wb);
}
