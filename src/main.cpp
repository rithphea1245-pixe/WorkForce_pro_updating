#include "AuthService.hpp"
#include "ExcelDatabase.hpp"
#include "Menu.hpp"
#include "Utils.hpp"
#include "WorkerService.hpp"

#include <exception>
#include <iostream>

int main() {
    try {
        ui::setupConsole();
        ExcelDatabase database;
        AuthService auth(database);
        WorkerService workers(database);
        Menu menu(auth, workers);
        menu.run();
        return 0;
    } catch (const std::exception& ex) {
        ui::printError(std::string("Fatal error: ") + ex.what());
        return 1;
    }
}
