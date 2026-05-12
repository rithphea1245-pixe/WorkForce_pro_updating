#pragma once

#include "AuthService.hpp"
#include "Models.hpp"
#include "WorkerService.hpp"

class Menu {
public:
    Menu(AuthService& authService, WorkerService& workerService);
    void run();

private:
    AuthService& auth;
    WorkerService& workers;

    void showMainMenu();
    void login();
    void registerAccount();
    void aboutSystem();

    void adminDashboard(const User& user);
    void managerDashboard(const User& user);
    void workerDashboard(const User& user);
    void guestDashboard();

    void addWorker();
    void viewWorkers();
    void sortWorkers();
    void searchWorker();
    void updateWorker();
    void deleteWorker();
    void manageAttendance();
    void manageSalary();
    void assignTask();
    void viewTasks();
    void viewReports();

    void viewMyProfile(const User& user);
    void viewMyAttendance(const User& user);
    void viewMySalary(const User& user);
    void viewMyTasks(const User& user);
    void updateMyTaskStatus(const User& user);
};
