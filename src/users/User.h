#pragma once

#include <string>

// registered user record
struct User
{
    // unique 10-digit ID
    std::string username;
    std::string fullName;
    // stored in lowercase
    std::string email;
    // std::hash password digest
    unsigned long long passwordHash = 0;
};
