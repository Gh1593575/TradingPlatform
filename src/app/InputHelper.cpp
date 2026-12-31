#include "app/InputHelper.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <iostream>

namespace
{
constexpr double MAX_INPUT_VALUE = 1e12;

// parse full string strictly
template <typename T, typename Parser>
bool parseStrict(const std::string& line, Parser parse, T& out)
{
    try
    {
        size_t pos = 0;
        T value = parse(line, &pos);
        if (pos != line.size())
        {
            return false;
        }
        out = value;
        return true;
    }
    catch (const std::exception&)
    {
        return false;
    }
}
}

// strip leading and trailing whitespace
std::string InputHelper::trim(const std::string& s)
{
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos)
    {
        return "";
    }
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// read a line from stdin
std::string InputHelper::readLine(const std::string& prompt, bool trimResult)
{
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line))
    {
        throw InputStreamClosed();
    }
    if (trimResult)
    {
        return trim(line);
    }
    // drop stray CR/LF endings
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n'))
    {
        line.pop_back();
    }
    return line;
}

std::string InputHelper::readNonEmpty(const std::string& prompt)
{
    while (true)
    {
        std::string line = readLine(prompt);
        if (!line.empty())
        {
            return line;
        }
        std::cout << "Input cannot be empty. Please try again." << std::endl;
    }
}

int InputHelper::readIntInRange(const std::string& prompt, int min, int max,
                                std::optional<int> defaultValue)
{
    while (true)
    {
        std::string line = readLine(prompt);
        // accept default on Enter
        if (line.empty() && defaultValue.has_value())
        {
            return *defaultValue;
        }
        int value = 0;
        if (parseStrict(line, [](const std::string& s, size_t* p) { return std::stoi(s, p); }, value) &&
            value >= min && value <= max)
        {
            return value;
        }
        std::cout << "Invalid choice. Please enter a whole number from " << min
                  << " to " << max << "." << std::endl;
    }
}

double InputHelper::readPositiveDouble(const std::string& prompt)
{
    while (true)
    {
        std::string line = readLine(prompt);
        double value = 0;
        if (parseStrict(line, [](const std::string& s, size_t* p) { return std::stod(s, p); }, value) &&
            std::isfinite(value) && value > 0 && value <= MAX_INPUT_VALUE)
        {
            return value;
        }
        std::cout << "Invalid number. Enter a positive number (e.g. 250.5)." << std::endl;
    }
}

bool InputHelper::confirm(const std::string& prompt)
{
    while (true)
    {
        std::string line = toUpper(readLine(prompt + " (y/n): "));
        if (line == "Y" || line == "YES")
        {
            return true;
        }
        if (line == "N" || line == "NO")
        {
            return false;
        }
        std::cout << "Please answer y or n." << std::endl;
    }
}

std::string InputHelper::toUpper(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c)
                   {
                       return static_cast<char>(std::toupper(c));
                   });
    return s;
}

std::string InputHelper::toLower(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c)
                   {
                       return static_cast<char>(std::tolower(c));
                   });
    return s;
}
