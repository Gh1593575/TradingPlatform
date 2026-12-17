#pragma once

#include <string>

/**
 * Small collection of date/time helpers.
 * All times are handled as "epoch seconds" (seconds since 1970-01-01 00:00:00 UTC)
 * so that time buckets and date ranges can be compared with simple arithmetic.
 */
class DateTimeUtils
{
    public:
        static const long long SECONDS_PER_DAY = 86400;

        /** Parses "YYYY/MM/DD HH:MM:SS[.ffffff]", "YYYY-MM-DD HH:MM", or "YYYY-MM-DD".
         *  Returns false if the text is not a valid date/time.
         *  hasTime (optional) is set to true if a time part was supplied. */
        static bool parse(const std::string& text, long long& epoch, bool* hasTime = nullptr);

        /** Epoch -> "YYYY-MM-DD HH:MM" (used for the OHLC table) */
        static std::string formatMinute(long long epoch);

        /** Epoch -> "YYYY-MM-DD" */
        static std::string formatDate(long long epoch);

        /** Epoch (+ microseconds) -> "YYYY/MM/DD HH:MM:SS.ffffff" (same format as the market CSV) */
        static std::string formatDataset(long long epoch, int micros = 0);

        /** Current system time (UTC) in the market CSV format */
        static std::string currentTimestamp();

        /** Midnight (00:00:00) of the day containing the epoch */
        static long long startOfDay(long long epoch);

    private:
        static long long daysFromCivil(int y, unsigned m, unsigned d);
        static void civilFromDays(long long z, int& y, unsigned& m, unsigned& d);
};
