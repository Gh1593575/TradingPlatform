#pragma once

#include <string>
#include <vector>

// writes user CSV files
class CSVWriter
{
public:
    // append one row
    static void appendRow(const std::string& file,
                          const std::string& header,
                          const std::vector<std::string>& row);
    // overwrite entire file
    static void writeAll(const std::string& file,
                         const std::string& header,
                         const std::vector<std::vector<std::string>>& rows);
    // format double for CSV
    static std::string num(double value, int decimals = 8);

private:
    // join fields with commas
    static std::string join(const std::vector<std::string>& row);
};
