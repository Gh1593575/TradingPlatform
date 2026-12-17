#pragma once

#include "users/User.h"
#include <string>
#include <vector>

/**
 * TASK 2: registration, login and password reset.
 * Users are persisted in USERS_REGISTER.CSV:
 *   username,full_name,email,password_hash
 */
class UserManager
{
    public:
        explicit UserManager(const std::string& registerFile = "data/users/USERS_REGISTER.CSV");

        /** Validation helpers - return true if valid, otherwise put a message in 'error' */
        static bool validateName(const std::string& name, std::string& error);
        static bool validateEmail(const std::string& email, std::string& error);
        static bool validatePassword(const std::string& password, std::string& error);

        /** True if a user with this e-mail address already exists (case-insensitive) */
        bool emailExists(const std::string& email) const;

        /** Creates and stores a new user with a unique 10-digit username. Throws on file errors. */
        User registerUser(const std::string& fullName, const std::string& email, const std::string& password);

        /** Checks username + password (compares hashes). On success 'user' is filled in. */
        bool authenticate(const std::string& username, const std::string& password, User& user) const;

        /** Password reset: requires username, e-mail and full name to match the stored record. */
        bool resetPassword(const std::string& username, const std::string& email,
                           const std::string& fullName, const std::string& newPassword);

    private:
        std::string registerFile;
        std::vector<User> users;

        void load();
        void saveAll() const;
        std::string generateUniqueUsername() const;
        bool usernameExists(const std::string& username) const;
        static unsigned long long hashPassword(const std::string& password);
        static std::string toLower(std::string s);
        static const std::string HEADER;
};
