#pragma once

#include <string>

// UTC epoch helpers
class DateTimeUtils
{
public:
    // seconds in a day
    static const long long SECONDS_PER_DAY = 86400;

    // parse date/time string
    static bool parse(const std::string& text, long long& epoch, bool* hasTime = nullptr);
    // format as YYYY-MM-DD HH:MM
    static std::string formatMinute(long long epoch);
    // dataset CSV timestamp format
    static std::string formatDataset(long long epoch, int micros = 0);
    // current UTC time
    static std::string currentTimestamp();
    // midnight of that day
    static long long startOfDay(long long epoch);

private:
    // calendar date to epoch days
    static long long daysFromCivil(int y, unsigned m, unsigned d);
    // epoch days to calendar date
    static void civilFromDays(long long z, int& y, unsigned& m, unsigned& d);
};
