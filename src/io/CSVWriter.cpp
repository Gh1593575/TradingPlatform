#include "io/CSVWriter.h"
#include <fstream>
#include <stdexcept>
#include <sstream>
#include <iomanip>

std::string CSVWriter::join(const std::vector<std::string>& row)
{
    std::string line;
    for (size_t i = 0; i < row.size(); ++i)
    {
        if (i > 0) line += ',';
        line += row[i];
    }
    return line;
}

void CSVWriter::appendRow(const std::string& file,
                          const std::string& header,
                          const std::vector<std::string>& row)
{
    bool needsHeader;
    {
        std::ifstream check{file};
        needsHeader = !check.good() || check.peek() == std::ifstream::traits_type::eof();
    }
    std::ofstream out{file, std::ios::app};
    if (!out.is_open()) throw std::runtime_error("Cannot write to " + file);
    if (needsHeader) out << header << "\n";
    out << join(row) << "\n";
    if (!out.good()) throw std::runtime_error("Write failed for " + file);
}

void CSVWriter::writeAll(const std::string& file,
                         const std::string& header,
                         const std::vector<std::vector<std::string>>& rows)
{
    std::ofstream out{file, std::ios::trunc};
    if (!out.is_open()) throw std::runtime_error("Cannot write to " + file);
    out << header << "\n";
    for (const auto& row : rows) out << join(row) << "\n";
    if (!out.good()) throw std::runtime_error("Write failed for " + file);
}

std::string CSVWriter::num(double value, int decimals)
{
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(decimals) << value;
    return ss.str();
}
