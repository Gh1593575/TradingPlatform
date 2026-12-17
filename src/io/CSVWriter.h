#pragma once

#include <string>
#include <vector>

/** Writes the user data CSV files (register, wallet, wallet log, trading log). */
class CSVWriter
{
    public:
        /** Appends one row. If the file is new/empty the header line is written first. */
        static void appendRow(const std::string& file,
                              const std::string& header,
                              const std::vector<std::string>& row);

        /** Replaces the whole file with the header + rows */
        static void writeAll(const std::string& file,
                             const std::string& header,
                             const std::vector<std::vector<std::string>>& rows);

        /** Formats a number with fixed decimals for storing in a CSV */
        static std::string num(double value, int decimals = 8);

    private:
        static std::string join(const std::vector<std::string>& row);
};
