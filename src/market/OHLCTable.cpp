#include "market/OHLCTable.h"
#include "io/DateTimeUtils.h"
#include <iomanip>
#include <utility>

OHLCTable OHLCTable::build(const std::vector<OrderBookEntry>& entries, long long intervalSeconds)
{
    OHLCTable table;

    // 1. parse timestamps once (skipping unparsable rows) and find the earliest time
    std::vector<std::pair<long long, double>> points; // (epoch seconds, price)
    points.reserve(entries.size());
    long long earliest = 0;
    for (const OrderBookEntry& e : entries)
    {
        long long t;
        if (!DateTimeUtils::parse(e.timestamp, t)) continue;
        if (points.empty() || t < earliest) earliest = t;
        points.emplace_back(t, e.price);
    }
    if (points.empty()) return table;

    // 2. choose where buckets start counting from
    long long anchor = (intervalSeconds >= DAILY)
                        ? DateTimeUtils::startOfDay(earliest)   // daily: midnight
                        : earliest - (earliest % 60);           // otherwise: first record's minute

    // 3. walk through the records in order, opening a new OHLC row whenever the bucket changes
    long long currentBucket = -1;
    for (const auto& p : points)
    {
        long long bucket = anchor + ((p.first - anchor) / intervalSeconds) * intervalSeconds;
        if (table.rows.empty() || bucket != currentBucket)
        {
            table.rows.emplace_back(bucket, p.second);
            currentBucket = bucket;
        }
        else
        {
            table.rows.back().addPrice(p.second);
        }
    }
    return table;
}

void OHLCTable::print(std::ostream& os) const
{
    os << std::left << std::setw(18) << "Date & Time"
       << std::right << std::setw(16) << "Open"
       << std::setw(16) << "High"
       << std::setw(16) << "Low"
       << std::setw(16) << "Close" << "\n";
    os << std::string(82, '-') << "\n";
    os << std::fixed << std::setprecision(8);
    for (const OHLCEntry& r : rows)
    {
        os << std::left << std::setw(18) << r.getLabel()
           << std::right << std::setw(16) << r.open
           << std::setw(16) << r.high
           << std::setw(16) << r.low
           << std::setw(16) << r.close << "\n";
    }
    os << std::defaultfloat;
}
