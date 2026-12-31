#pragma once

#include "users/User.h"
#include <string>
#include <vector>

// manages user accounts
class UserManager
{
public:
    // load accounts from CSV
    explicit UserManager(const std::string& file = "data/users/USERS_REGISTER.CSV");

    // check full name format
    static bool validateName(const std::string& name, std::string& error);
    // check email syntax
    static bool validateEmail(const std::string& email, std::string& error);
    // check password length
    static bool validatePassword(const std::string& password, std::string& error);

    // case-insensitive email lookup
    bool emailExists(const std::string& email) const;
    // create and persist user
    User registerUser(const std::string& fullName,
                      const std::string& email,
                      const std::string& password);
    // verify username and password
    bool authenticate(const std::string& username,
                      const std::string& password,
                      User& user) const;
    // reset password if details match
    bool resetPassword(const std::string& username,
                       const std::string& email,
                       const std::string& fullName,
                       const std::string& newPassword);

private:
    std::string registerFile;
    std::vector<User> users;

    // load users from disk
    void load();
    // rewrite users CSV
    void saveAll() const;
    // random unused 10-digit ID
    std::string generateUniqueUsername() const;
    // check if username exists
    bool usernameExists(const std::string& username) const;
    // std::hash of password
    static unsigned long long hashPassword(const std::string& password);
    static const std::string HEADER;
};
