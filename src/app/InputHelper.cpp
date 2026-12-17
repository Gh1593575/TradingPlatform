#include "app/InputHelper.h"
#include <iostream>
#include <cmath>
#include <cctype>
#include <algorithm>

std::string InputHelper::trim(const std::string& s)
{
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

std::string InputHelper::readLine(const std::string& prompt, bool trimResult)
{
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line))
    {
        throw InputStreamClosed();
    }
    if (trimResult) return trim(line);
    // keep spaces (e.g. in passwords) but drop a stray Windows carriage return
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
    return line;
}

std::string InputHelper::readNonEmpty(const std::string& prompt)
{
    while (true)
    {
        std::string line = readLine(prompt);
        if (!line.empty()) return line;
        std::cout << "Input cannot be empty. Please try again." << std::endl;
    }
}

int InputHelper::readIntInRange(const std::string& prompt, int min, int max,
                                std::optional<int> defaultValue)
{
    while (true)
    {
        std::string line = readLine(prompt);
        if (line.empty() && defaultValue.has_value()) return *defaultValue;
        try
        {
            size_t pos = 0;
            int value = std::stoi(line, &pos);
            if (pos != line.size()) throw std::invalid_argument("trailing characters");
            if (value >= min && value <= max) return value;
        }
        catch (const std::exception&)
        {
            // fall through to the error message below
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
        try
        {
            size_t pos = 0;
            double value = std::stod(line, &pos);
            if (pos != line.size()) throw std::invalid_argument("trailing characters");
            if (std::isfinite(value) && value > 0 && value <= 1e12) return value;
        }
        catch (const std::exception&)
        {
            // fall through
        }
        std::cout << "Invalid number. Enter a positive number (e.g. 250.5)." << std::endl;
    }
}

bool InputHelper::confirm(const std::string& prompt)
{
    while (true)
    {
        std::string line = toUpper(readLine(prompt + " (y/n): "));
        if (line == "Y" || line == "YES") return true;
        if (line == "N" || line == "NO") return false;
        std::cout << "Please answer y or n." << std::endl;
    }
}

std::string InputHelper::toUpper(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}
