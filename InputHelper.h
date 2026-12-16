#pragma once

#include <string>
#include <stdexcept>
#include <optional>

/** Thrown when stdin is closed (Ctrl+D / Ctrl+Z or the end of piped input),
 *  so the program can exit cleanly instead of looping forever. */
class InputStreamClosed : public std::runtime_error
{
    public:
        InputStreamClosed() : std::runtime_error("Input stream closed") {}
};

/**
 * Central place for reading and validating console input (TASK 5).
 * Every function keeps asking until the input is valid, so callers never
 * receive bad data and the program never crashes on a typo.
 */
class InputHelper
{
    public:
        /** Removes leading/trailing whitespace */
        static std::string trim(const std::string& s);

        /** Reads one line (optionally trimmed). Throws InputStreamClosed on EOF. */
        static std::string readLine(const std::string& prompt, bool trimResult = true);

        /** Keeps asking until a non-empty line is entered */
        static std::string readNonEmpty(const std::string& prompt);

        /** Whole-number menu choice in [min, max]. If defaultValue is given, an empty line selects it. */
        static int readIntInRange(const std::string& prompt, int min, int max,
                                  std::optional<int> defaultValue = std::nullopt);

        /** Positive, finite number (e.g. an amount or a price) */
        static double readPositiveDouble(const std::string& prompt);

        /** y / n question */
        static bool confirm(const std::string& prompt);

        /** Converts a string to upper case (used for product names) */
        static std::string toUpper(std::string s);
};
