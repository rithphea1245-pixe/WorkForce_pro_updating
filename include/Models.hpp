#pragma once

#include <string>

struct Worker {
    std::string id;
    std::string name;
    std::string gender;
    int age = 0;
    std::string position;
    std::string department;
    double salary = 0.0;
    std::string phone;
    std::string address;
};

struct User {
    std::string username;
    std::string password;
    std::string role;
    std::string workerId;
};

struct AttendanceRecord {
    std::string workerId;
    std::string date;
    std::string status;
    std::string note;
};

struct TaskRecord {
    std::string taskId;
    std::string workerId;
    std::string taskName;
    std::string deadline;
    std::string status;
};
