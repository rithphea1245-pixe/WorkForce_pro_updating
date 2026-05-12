#pragma once

#include "ExcelDatabase.hpp"
#include "Models.hpp"

#include <optional>
#include <string>
#include <vector>

class WorkerService {
public:
    explicit WorkerService(ExcelDatabase& database);

    void reload();
    void save() const;

    const std::vector<Worker>& getWorkers() const;
    const std::vector<AttendanceRecord>& getAttendance() const;
    const std::vector<TaskRecord>& getTasks() const;

    bool addWorker(const Worker& worker);
    bool updateWorker(const std::string& id, const Worker& updatedWorker);
    bool deleteWorker(const std::string& id);
    Worker* findWorker(const std::string& id);
    const Worker* findWorker(const std::string& id) const;
    std::vector<Worker> searchWorkers(int field, const std::string& keyword) const;
    std::vector<Worker> searchBySalary(int mode, double value, double maxValue = 0) const;

    void markAttendance(const AttendanceRecord& record);
    void assignTask(const TaskRecord& task);
    bool updateTaskStatus(const std::string& taskId, const std::string& workerId, const std::string& status);
    bool updateSalary(const std::string& workerId, double salary);

    std::vector<AttendanceRecord> attendanceForWorker(const std::string& workerId) const;
    std::vector<TaskRecord> tasksForWorker(const std::string& workerId) const;

    std::string nextWorkerId() const;
    std::string nextTaskId() const;

private:
    ExcelDatabase& database;
    std::vector<Worker> workers;
    std::vector<AttendanceRecord> attendance;
    std::vector<TaskRecord> tasks;
};
