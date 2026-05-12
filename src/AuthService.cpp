#include "AuthService.hpp"

#include "Utils.hpp"

AuthService::AuthService(ExcelDatabase& database) : database(database) {
    reload();
}

void AuthService::reload() {
    users = database.loadUsers();
}

std::optional<User> AuthService::login(const std::string& username, const std::string& password) const {
    for (const auto& user : users) {
        if (ui::toLower(user.username) == ui::toLower(username) && user.password == password) {
            return user;
        }
    }
    return std::nullopt;
}

bool AuthService::registerUser(const User& user) {
    if (usernameExists(user.username)) return false;
    users.push_back(user);
    database.saveUsers(users);
    return true;
}

bool AuthService::usernameExists(const std::string& username) const {
    for (const auto& user : users) {
        if (ui::toLower(user.username) == ui::toLower(username)) return true;
    }
    return false;
}
