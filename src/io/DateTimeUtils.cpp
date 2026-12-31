#include "io/DateTimeUtils.h"
#include <cctype>
#include <chrono>
#include <cstdio>

namespace
{
struct CalendarTime
{
    int year = 0;
    unsigned month = 0;
    unsigned day = 0;
    int hour = 0;
    int minute = 0;
    int second = 0;
};
}

// days since 1970-01-01 (Hinnant algorithm)
long long DateTimeUtils::daysFromCivil(int y, unsigned m, unsigned d)
{
    y -= m <= 2;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<long long>(doe) - 719468;
}

// inverse of daysFromCivil
void DateTimeUtils::civilFromDays(long long z, int& y, unsigned& m, unsigned& d)
{
    z += 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    y = static_cast<int>(yoe) + static_cast<int>(era) * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    d = doy - (153 * mp + 2) / 5 + 1;
    m = mp < 10 ? mp + 3 : mp - 9;
    y += (m <= 2);
}

// split epoch into calendar parts
static CalendarTime splitEpoch(long long epoch, void (*toCivil)(long long, int&, unsigned&, unsigned&))
{
    long long days = epoch / DateTimeUtils::SECONDS_PER_DAY;
    long long rem = epoch % DateTimeUtils::SECONDS_PER_DAY;
    // handle pre-1970 epochs
    if (rem < 0)
    {
        rem += DateTimeUtils::SECONDS_PER_DAY;
        --days;
    }
    CalendarTime ct;
    toCivil(days, ct.year, ct.month, ct.day);
    ct.hour = static_cast<int>(rem / 3600);
    ct.minute = static_cast<int>((rem % 3600) / 60);
    ct.second = static_cast<int>(rem % 60);
    return ct;
}

// parse supported date/time formats
bool DateTimeUtils::parse(const std::string& text, long long& epoch, bool* hasTime)
{
    if (text.empty() || text.size() > 40)
    {
        return false;
    }

    // accept / or - separators
    std::string s = text;
    for (char& c : s)
    {
        if (c == '/')
        {
            c = '-';
        }
    }

    int y = 0;
    int mo = 0;
    int d = 0;
    int h = 0;
    int mi = 0;
    int sec = 0;
    int consumed = 0;
    int n = std::sscanf(s.c_str(), "%d-%d-%d%n %d:%d%n:%d%n",
                        &y, &mo, &d, &consumed, &h, &mi, &consumed, &sec, &consumed);
    // date, date+HM, or date+HMS
    if (n != 3 && n != 5 && n != 6)
    {
        return false;
    }

    // reject trailing junk except fraction
    if (consumed != static_cast<int>(s.size()))
    {
        if (n != 6 || s[consumed] != '.' || consumed + 1 >= static_cast<int>(s.size()))
        {
            return false;
        }
        for (size_t i = static_cast<size_t>(consumed) + 1; i < s.size(); ++i)
        {
            if (!std::isdigit(static_cast<unsigned char>(s[i])))
            {
                return false;
            }
        }
    }

    if (y < 1970 || y > 2999 || mo < 1 || mo > 12 || d < 1 || d > 31)
    {
        return false;
    }
    if (h < 0 || h > 23 || mi < 0 || mi > 59 || sec < 0 || sec > 59)
    {
        return false;
    }

    // reject impossible dates (Feb 30)
    long long days = daysFromCivil(y, static_cast<unsigned>(mo), static_cast<unsigned>(d));
    int y2 = 0;
    unsigned m2 = 0;
    unsigned d2 = 0;
    civilFromDays(days, y2, m2, d2);
    if (y2 != y || static_cast<int>(m2) != mo || static_cast<int>(d2) != d)
    {
        return false;
    }

    epoch = days * SECONDS_PER_DAY + h * 3600 + mi * 60 + sec;
    if (hasTime != nullptr)
    {
        *hasTime = (n >= 5);
    }
    return true;
}

std::string DateTimeUtils::formatMinute(long long epoch)
{
    CalendarTime ct = splitEpoch(epoch, civilFromDays);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d-%02u-%02u %02d:%02d",
                  ct.year, ct.month, ct.day, ct.hour, ct.minute);
    return buf;
}

std::string DateTimeUtils::formatDataset(long long epoch, int micros)
{
    CalendarTime ct = splitEpoch(epoch, civilFromDays);
    char buf[48];
    std::snprintf(buf, sizeof(buf), "%04d/%02u/%02u %02d:%02d:%02d.%06d",
                  ct.year, ct.month, ct.day, ct.hour, ct.minute, ct.second, micros);
    return buf;
}

std::string DateTimeUtils::currentTimestamp()
{
    using namespace std::chrono;
    auto now = system_clock::now();
    long long secs = duration_cast<seconds>(now.time_since_epoch()).count();
    int micros = static_cast<int>(duration_cast<microseconds>(now.time_since_epoch()).count() % 1000000);
    return formatDataset(secs, micros);
}

long long DateTimeUtils::startOfDay(long long epoch)
{
    long long r = epoch % SECONDS_PER_DAY;
    if (r < 0)
    {
        r += SECONDS_PER_DAY;
    }
    return epoch - r;
}
