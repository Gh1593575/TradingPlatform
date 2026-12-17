#pragma once

#include <string>

/** A registered trading user (one row of USERS_REGISTER.CSV). */
struct User
{
    std::string username;      // unique 10-digit number, generated at registration
    std::string fullName;
    std::string email;         // stored in lower case
    unsigned long long passwordHash = 0; // std::hash of the password - the password itself is never stored
};
