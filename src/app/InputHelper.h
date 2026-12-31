#pragma once

#include <optional>
#include <stdexcept>
#include <string>

// thrown on stdin EOF
class InputStreamClosed : public std::runtime_error
{
public:
    InputStreamClosed() : std::runtime_error("Input stream closed")
    {
    }
};

// console input validation helpers
class InputHelper
{
public:
    // strip outer whitespace
    static std::string trim(const std::string& s);
    // read one line
    static std::string readLine(const std::string& prompt, bool trimResult = true);
    // keep asking until non-empty
    static std::string readNonEmpty(const std::string& prompt);
    // menu choice in range
    static int readIntInRange(const std::string& prompt, int min, int max,
                              std::optional<int> defaultValue = std::nullopt);
    // positive finite amount or price
    static double readPositiveDouble(const std::string& prompt);
    // yes/no prompt
    static bool confirm(const std::string& prompt);
    // case conversion copies
    static std::string toUpper(std::string s);
    static std::string toLower(std::string s);
};
