#include "users/UserManager.h"
#include "app/InputHelper.h"
#include "io/CSVReader.h"
#include "io/CSVWriter.h"
#include <algorithm>
#include <cctype>
#include <functional>
#include <random>

const std::string UserManager::HEADER = "username,full_name,email,password_hash";

// load users at startup
UserManager::UserManager(const std::string& file) : registerFile(file)
{
    load();
}

// read registered users from CSV
void UserManager::load()
{
    users.clear();
    for (const auto& row : CSVReader::readRows(registerFile, true))
    {
        if (row.size() != 4)
        {
            continue;
        }
        try
        {
            User u;
            u.username = row[0];
            u.fullName = row[1];
            u.email = row[2];
            u.passwordHash = std::stoull(row[3]);
            users.push_back(u);
        }
        catch (const std::exception&)
        {
            // skip bad rows
        }
    }
}

// rewrite all user rows
void UserManager::saveAll() const
{
    std::vector<std::vector<std::string>> rows;
    for (const User& u : users)
    {
        rows.push_back({u.username, u.fullName, u.email, std::to_string(u.passwordHash)});
    }
    CSVWriter::writeAll(registerFile, HEADER, rows);
}

// validate allowed name characters
bool UserManager::validateName(const std::string& name, std::string& error)
{
    if (name.size() < 2 || name.size() > 60)
    {
        error = "Full name must be between 2 and 60 characters.";
        return false;
    }
    bool hasLetter = false;
    for (unsigned char c : name)
    {
        if (std::isalpha(c))
        {
            hasLetter = true;
        }
        else if (c != ' ' && c != '-' && c != '\'' && c != '.')
        {
            // commas would break CSV columns
            error = "Full name may only contain letters, spaces, hyphens, "
                    "apostrophes and dots.";
            return false;
        }
    }
    if (!hasLetter)
    {
        error = "Full name must contain letters.";
        return false;
    }
    return true;
}

// basic email syntax check
bool UserManager::validateEmail(const std::string& email, std::string& error)
{
    error = "Please enter a valid e-mail address (e.g. name@example.com).";
    if (email.size() < 5 || email.size() > 100)
    {
        return false;
    }
    // no spaces or commas
    for (unsigned char c : email)
    {
        if (std::isspace(c) || c == ',')
        {
            return false;
        }
    }
    // exactly one @ sign
    size_t at = email.find('@');
    if (at == std::string::npos || at == 0 || at != email.rfind('@'))
    {
        return false;
    }
    // need a dot in domain
    std::string domain = email.substr(at + 1);
    size_t dot = domain.find('.');
    if (dot == std::string::npos || dot == 0 || domain.back() == '.')
    {
        return false;
    }
    return true;
}

// enforce password length bounds
bool UserManager::validatePassword(const std::string& password, std::string& error)
{
    if (password.size() < 6 || password.size() > 64)
    {
        error = "Password must be between 6 and 64 characters.";
        return false;
    }
    return true;
}

// std::hash is non-cryptographic
unsigned long long UserManager::hashPassword(const std::string& password)
{
    return static_cast<unsigned long long>(std::hash<std::string>{}(password));
}

// check if username exists
bool UserManager::usernameExists(const std::string& username) const
{
    return std::any_of(users.begin(), users.end(),
                       [&](const User& u)
                       {
                           return u.username == username;
                       });
}

// pick unused 10-digit username
std::string UserManager::generateUniqueUsername() const
{
    std::mt19937_64 rng{std::random_device{}()};
    std::uniform_int_distribution<long long> dist(1000000000LL, 9999999999LL);
    std::string candidate;
    do
    {
        candidate = std::to_string(dist(rng));
    }
    while (usernameExists(candidate));
    return candidate;
}

// case-insensitive email check
bool UserManager::emailExists(const std::string& email) const
{
    std::string lower = InputHelper::toLower(email);
    return std::any_of(users.begin(), users.end(),
                       [&](const User& u)
                       {
                           return u.email == lower;
                       });
}

// register and save new user
User UserManager::registerUser(const std::string& fullName,
                               const std::string& email,
                               const std::string& password)
{
    User u;
    u.username = generateUniqueUsername();
    u.fullName = fullName;
    u.email = InputHelper::toLower(email);
    u.passwordHash = hashPassword(password);

    // write to disk before caching
    CSVWriter::appendRow(registerFile, HEADER,
                         {u.username, u.fullName, u.email, std::to_string(u.passwordHash)});
    users.push_back(u);
    return u;
}

// verify credentials by hash
bool UserManager::authenticate(const std::string& username,
                               const std::string& password,
                               User& user) const
{
    unsigned long long hash = hashPassword(password);
    for (const User& u : users)
    {
        if (u.username == username && u.passwordHash == hash)
        {
            user = u;
            return true;
        }
    }
    return false;
}

// update password when profile matches
bool UserManager::resetPassword(const std::string& username,
                                const std::string& email,
                                const std::string& fullName,
                                const std::string& newPassword)
{
    for (User& u : users)
    {
        if (u.username == username && u.email == InputHelper::toLower(email) &&
            InputHelper::toLower(u.fullName) == InputHelper::toLower(fullName))
        {
            u.passwordHash = hashPassword(newPassword);
            saveAll();
            return true;
        }
    }
    return false;
}
