#include "WorkerService.hpp"

#include "Utils.hpp"

#include <algorithm>
#include <cctype>

WorkerService::WorkerService(ExcelDatabase& database) : database(database) {
    reload();
}

void WorkerService::reload() {
    workers = database.loadWorkers();
    attendance = database.loadAttendance();
    tasks = database.loadTasks();
}

void WorkerService::save() const {
    database.saveWorkers(workers);
    database.saveAttendance(attendance);
    database.saveTasks(tasks);
}

const std::vector<Worker>& WorkerService::getWorkers() const {
    return workers;
}

const std::vector<AttendanceRecord>& WorkerService::getAttendance() const {
    return attendance;
}

const std::vector<TaskRecord>& WorkerService::getTasks() const {
    return tasks;
}

bool WorkerService::addWorker(const Worker& worker) {
    if (findWorker(worker.id) != nullptr) return false;
    workers.push_back(worker);
    database.saveWorkers(workers);
    return true;
}

bool WorkerService::updateWorker(const std::string& id, const Worker& updatedWorker) {
    for (auto& worker : workers) {
        if (ui::toLower(worker.id) == ui::toLower(id)) {
            worker = updatedWorker;
            database.saveWorkers(workers);
            return true;
        }
    }
    return false;
}

bool WorkerService::deleteWorker(const std::string& id) {
    auto before = workers.size();
    workers.erase(std::remove_if(workers.begin(), workers.end(), [&](const Worker& worker) {
        return ui::toLower(worker.id) == ui::toLower(id);
    }), workers.end());

    if (workers.size() == before) return false;

    attendance.erase(std::remove_if(attendance.begin(), attendance.end(), [&](const AttendanceRecord& record) {
        return ui::toLower(record.workerId) == ui::toLower(id);
    }), attendance.end());

    tasks.erase(std::remove_if(tasks.begin(), tasks.end(), [&](const TaskRecord& task) {
        return ui::toLower(task.workerId) == ui::toLower(id);
    }), tasks.end());

    save();
    return true;
}

Worker* WorkerService::findWorker(const std::string& id) {
    for (auto& worker : workers) {
        if (ui::toLower(worker.id) == ui::toLower(id)) return &worker;
    }
    return nullptr;
}

const Worker* WorkerService::findWorker(const std::string& id) const {
    for (const auto& worker : workers) {
        if (ui::toLower(worker.id) == ui::toLower(id)) return &worker;
    }
    return nullptr;
}

// field: 1=ID, 2=Name, 3=Department, 4=Position, 6=Gender
// salaryMode: 1=equal, 2=>=, 3=<=, 4=range
std::vector<Worker> WorkerService::searchWorkers(int field, const std::string& keyword) const {
    std::vector<Worker> results;
    std::string kw = ui::toLower(ui::trim(keyword));
    for (const auto& w : workers) {
        bool match = false;
        switch (field) {
            case 1: match = ui::toLower(w.id).find(kw)         != std::string::npos; break;
            case 2: match = ui::toLower(w.name).find(kw)       != std::string::npos; break;
            case 3: match = ui::toLower(w.department).find(kw) != std::string::npos; break;
            case 4: match = ui::toLower(w.position).find(kw)   != std::string::npos; break;
            case 6: match = ui::toLower(w.gender).find(kw)     != std::string::npos; break;
            default: break;
        }
        if (match) results.push_back(w);
    }
    return results;
}

// dedicated salary search with mode and optional max
std::vector<Worker> WorkerService::searchBySalary(int mode, double value, double maxValue) const {
    std::vector<Worker> results;
    for (const auto& w : workers) {
        bool match = false;
        switch (mode) {
            case 1: match = (w.salary == value);                         break; // exact
            case 2: match = (w.salary >= value);                         break; // >=
            case 3: match = (w.salary <= value);                         break; // <=
            case 4: match = (w.salary >= value && w.salary <= maxValue); break; // range
            default: break;
        }
        if (match) results.push_back(w);
    }
    return results;
}

void WorkerService::markAttendance(const AttendanceRecord& record) {
    attendance.push_back(record);
    database.saveAttendance(attendance);
}

void WorkerService::assignTask(const TaskRecord& task) {
    tasks.push_back(task);
    database.saveTasks(tasks);
}

bool WorkerService::updateTaskStatus(const std::string& taskId, const std::string& workerId, const std::string& status) {
    for (auto& task : tasks) {
        if (ui::toLower(task.taskId) == ui::toLower(taskId) &&
            (workerId.empty() || ui::toLower(task.workerId) == ui::toLower(workerId))) {
            task.status = status;
            database.saveTasks(tasks);
            return true;
        }
    }
    return false;
}

bool WorkerService::updateSalary(const std::string& workerId, double salary) {
    Worker* worker = findWorker(workerId);
    if (worker == nullptr) return false;
    worker->salary = salary;
    database.saveWorkers(workers);
    return true;
}

std::vector<AttendanceRecord> WorkerService::attendanceForWorker(const std::string& workerId) const {
    std::vector<AttendanceRecord> result;
    for (const auto& record : attendance) {
        if (ui::toLower(record.workerId) == ui::toLower(workerId)) {
            result.push_back(record);
        }
    }
    return result;
}

std::vector<TaskRecord> WorkerService::tasksForWorker(const std::string& workerId) const {
    std::vector<TaskRecord> result;
    for (const auto& task : tasks) {
        if (ui::toLower(task.workerId) == ui::toLower(workerId)) {
            result.push_back(task);
        }
    }
    return result;
}

std::string WorkerService::nextWorkerId() const {
    int maxNumber = 0;
    for (const auto& worker : workers) {
        if (worker.id.size() > 1 && std::toupper(static_cast<unsigned char>(worker.id[0])) == 'W') {
            try {
                maxNumber = (std::max)(maxNumber, std::stoi(worker.id.substr(1)));
            } catch (...) {}
        }
    }
    return ui::makeId("W", maxNumber + 1);
}

std::string WorkerService::nextTaskId() const {
    int maxNumber = 0;
    for (const auto& task : tasks) {
        if (task.taskId.size() > 1 && std::toupper(static_cast<unsigned char>(task.taskId[0])) == 'T') {
            try {
                maxNumber = (std::max)(maxNumber, std::stoi(task.taskId.substr(1)));
            } catch (...) {}
        }
    }
    return ui::makeId("T", maxNumber + 1);
}
