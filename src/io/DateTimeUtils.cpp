#include "io/DateTimeUtils.h"
#include <cstdio>
#include <ctime>
#include <chrono>

// Days since 1970-01-01 for a civil date (proleptic Gregorian calendar).
long long DateTimeUtils::daysFromCivil(int y, unsigned m, unsigned d)
{
    y -= m <= 2;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<long long>(doe) - 719468;
}

// Inverse of daysFromCivil.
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

bool DateTimeUtils::parse(const std::string& text, long long& epoch, bool* hasTime)
{
    if (text.empty() || text.size() > 40) return false;

    // accept both 2020/06/01 and 2020-06-01 by normalising the separators
    std::string s = text;
    for (char& c : s) { if (c == '/') c = '-'; }

    int y = 0, mo = 0, d = 0, h = 0, mi = 0, sec = 0;
    int n = std::sscanf(s.c_str(), "%d-%d-%d %d:%d:%d", &y, &mo, &d, &h, &mi, &sec);
    // n == 3: date only, n == 5: date + HH:MM, n == 6: date + HH:MM:SS (fraction ignored)
    if (n != 3 && n != 5 && n != 6) return false;

    if (y < 1970 || y > 2999 || mo < 1 || mo > 12 || d < 1 || d > 31) return false;
    if (h < 0 || h > 23 || mi < 0 || mi > 59 || sec < 0 || sec > 59) return false;

    // reject impossible dates such as 2020-02-30 by round-tripping through the calendar
    long long days = daysFromCivil(y, static_cast<unsigned>(mo), static_cast<unsigned>(d));
    int y2; unsigned m2, d2;
    civilFromDays(days, y2, m2, d2);
    if (y2 != y || static_cast<int>(m2) != mo || static_cast<int>(d2) != d) return false;

    epoch = days * SECONDS_PER_DAY + h * 3600 + mi * 60 + sec;
    if (hasTime != nullptr) *hasTime = (n >= 5);
    return true;
}

std::string DateTimeUtils::formatMinute(long long epoch)
{
    long long days = epoch / SECONDS_PER_DAY;
    long long rem = epoch % SECONDS_PER_DAY;
    if (rem < 0) { rem += SECONDS_PER_DAY; --days; }
    int y; unsigned m, d;
    civilFromDays(days, y, m, d);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d-%02u-%02u %02d:%02d", y, m, d,
                  static_cast<int>(rem / 3600), static_cast<int>((rem % 3600) / 60));
    return buf;
}

std::string DateTimeUtils::formatDate(long long epoch)
{
    return formatMinute(epoch).substr(0, 10);
}

std::string DateTimeUtils::formatDataset(long long epoch, int micros)
{
    long long days = epoch / SECONDS_PER_DAY;
    long long rem = epoch % SECONDS_PER_DAY;
    if (rem < 0) { rem += SECONDS_PER_DAY; --days; }
    int y; unsigned m, d;
    civilFromDays(days, y, m, d);
    char buf[48];
    std::snprintf(buf, sizeof(buf), "%04d/%02u/%02u %02d:%02d:%02d.%06d", y, m, d,
                  static_cast<int>(rem / 3600), static_cast<int>((rem % 3600) / 60),
                  static_cast<int>(rem % 60), micros);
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
    if (r < 0) r += SECONDS_PER_DAY;
    return epoch - r;
}
