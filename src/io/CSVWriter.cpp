#include "io/CSVWriter.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

// join tokens as CSV line
std::string CSVWriter::join(const std::vector<std::string>& row)
{
    std::string line;
    for (size_t i = 0; i < row.size(); ++i)
    {
        if (i > 0)
        {
            line += ',';
        }
        line += row[i];
    }
    return line;
}

// append row, adding header once
void CSVWriter::appendRow(const std::string& file,
                          const std::string& header,
                          const std::vector<std::string>& row)
{
    // check if file is empty
    bool needsHeader = false;
    {
        std::ifstream check{file};
        needsHeader = !check.good() || check.peek() == std::ifstream::traits_type::eof();
    }
    std::ofstream out{file, std::ios::app};
    if (!out.is_open())
    {
        throw std::runtime_error("Cannot write to " + file);
    }
    if (needsHeader)
    {
        out << header << "\n";
    }
    out << join(row) << "\n";
    if (!out.good())
    {
        throw std::runtime_error("Write failed for " + file);
    }
}

// replace entire CSV file
void CSVWriter::writeAll(const std::string& file,
                         const std::string& header,
                         const std::vector<std::vector<std::string>>& rows)
{
    std::ofstream out{file, std::ios::trunc};
    if (!out.is_open())
    {
        throw std::runtime_error("Cannot write to " + file);
    }
    out << header << "\n";
    for (const auto& row : rows)
    {
        out << join(row) << "\n";
    }
    if (!out.good())
    {
        throw std::runtime_error("Write failed for " + file);
    }
}

// fixed-decimal formatting
std::string CSVWriter::num(double value, int decimals)
{
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(decimals) << value;
    return ss.str();
}
