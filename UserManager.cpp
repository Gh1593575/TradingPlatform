#include "UserManager.h"
#include "CSVReader.h"
#include "CSVWriter.h"
#include <functional>
#include <random>
#include <algorithm>
#include <cctype>

const std::string UserManager::HEADER = "username,full_name,email,password_hash";

UserManager::UserManager(const std::string& file) : registerFile(file)
{
    load();
}

void UserManager::load()
{
    users.clear();
    for (const auto& row : CSVReader::readRows(registerFile, true))
    {
        if (row.size() != 4) continue; // ignore damaged rows
        try
        {
            User u;
            u.username = row[0];
            u.fullName = row[1];
            u.email = row[2];
            u.passwordHash = std::stoull(row[3]);
            users.push_back(u);
        }
        catch (const std::exception&) { /* skip bad row */ }
    }
}

void UserManager::saveAll() const
{
    std::vector<std::vector<std::string>> rows;
    for (const User& u : users)
    {
        rows.push_back({u.username, u.fullName, u.email, std::to_string(u.passwordHash)});
    }
    CSVWriter::writeAll(registerFile, HEADER, rows);
}

// ---------- validation ----------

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
        if (std::isalpha(c)) hasLetter = true;
        else if (c != ' ' && c != '-' && c != '\'' && c != '.')
        {
            // commas are rejected on purpose: they would break the CSV format
            error = "Full name may only contain letters, spaces, hyphens, apostrophes and dots.";
            return false;
        }
    }
    if (!hasLetter) { error = "Full name must contain letters."; return false; }
    return true;
}

bool UserManager::validateEmail(const std::string& email, std::string& error)
{
    error = "Please enter a valid e-mail address (e.g. name@example.com).";
    if (email.size() < 5 || email.size() > 100) return false;
    for (unsigned char c : email)
    {
        if (std::isspace(c) || c == ',') return false;
    }
    size_t at = email.find('@');
    if (at == std::string::npos || at == 0 || at != email.rfind('@')) return false;
    std::string domain = email.substr(at + 1);
    size_t dot = domain.find('.');
    if (dot == std::string::npos || dot == 0 || domain.back() == '.') return false;
    return true;
}

bool UserManager::validatePassword(const std::string& password, std::string& error)
{
    if (password.size() < 6 || password.size() > 64)
    {
        error = "Password must be between 6 and 64 characters.";
        return false;
    }
    return true;
}

// ---------- helpers ----------

std::string UserManager::toLower(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

unsigned long long UserManager::hashPassword(const std::string& password)
{
    // std::hash as required by the brief (note: not a cryptographic hash)
    return static_cast<unsigned long long>(std::hash<std::string>{}(password));
}

bool UserManager::usernameExists(const std::string& username) const
{
    return std::any_of(users.begin(), users.end(),
                       [&](const User& u) { return u.username == username; });
}

std::string UserManager::generateUniqueUsername() const
{
    std::mt19937_64 rng{std::random_device{}()};
    std::uniform_int_distribution<long long> dist(1000000000LL, 9999999999LL); // always 10 digits
    std::string candidate;
    do
    {
        candidate = std::to_string(dist(rng));
    } while (usernameExists(candidate)); // regenerate on the (very unlikely) clash
    return candidate;
}

// ---------- operations ----------

bool UserManager::emailExists(const std::string& email) const
{
    std::string lower = toLower(email);
    return std::any_of(users.begin(), users.end(),
                       [&](const User& u) { return u.email == lower; });
}

User UserManager::registerUser(const std::string& fullName, const std::string& email,
                               const std::string& password)
{
    User u;
    u.username = generateUniqueUsername();
    u.fullName = fullName;
    u.email = toLower(email);
    u.passwordHash = hashPassword(password);

    // write first: only keep the user in memory if the file write worked
    CSVWriter::appendRow(registerFile, HEADER,
                         {u.username, u.fullName, u.email, std::to_string(u.passwordHash)});
    users.push_back(u);
    return u;
}

bool UserManager::authenticate(const std::string& username, const std::string& password,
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

bool UserManager::resetPassword(const std::string& username, const std::string& email,
                                const std::string& fullName, const std::string& newPassword)
{
    for (User& u : users)
    {
        if (u.username == username &&
            u.email == toLower(email) &&
            toLower(u.fullName) == toLower(fullName))
        {
            u.passwordHash = hashPassword(newPassword);
            saveAll();
            return true;
        }
    }
    return false;
}
