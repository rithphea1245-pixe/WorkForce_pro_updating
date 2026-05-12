#pragma once

#include "ExcelDatabase.hpp"
#include "Models.hpp"

#include <optional>
#include <string>
#include <vector>

class AuthService {
public:
    explicit AuthService(ExcelDatabase& database);

    std::optional<User> login(const std::string& username, const std::string& password) const;
    bool registerUser(const User& user);
    bool usernameExists(const std::string& username) const;
    void reload();

private:
    ExcelDatabase& database;
    std::vector<User> users;
};
