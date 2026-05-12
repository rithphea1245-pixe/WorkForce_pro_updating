#pragma once

#include "Models.hpp"

#include <filesystem>
#include <vector>

class ExcelDatabase {
public:
    ExcelDatabase();

    std::vector<Worker> loadWorkers() const;
    void saveWorkers(const std::vector<Worker>& workers) const;

    std::vector<User> loadUsers() const;
    void saveUsers(const std::vector<User>& users) const;

    std::vector<AttendanceRecord> loadAttendance() const;
    void saveAttendance(const std::vector<AttendanceRecord>& records) const;

    std::vector<TaskRecord> loadTasks() const;
    void saveTasks(const std::vector<TaskRecord>& tasks) const;

    void ensureFiles() const;

private:
    std::filesystem::path dataDir;
    std::filesystem::path workersFile;
    std::filesystem::path usersFile;
    std::filesystem::path attendanceFile;
    std::filesystem::path tasksFile;
};
