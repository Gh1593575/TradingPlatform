#include "market/OHLCTable.h"
#include "io/DateTimeUtils.h"
#include <iomanip>
#include <utility>

// build OHLC table from orders
OHLCTable OHLCTable::build(const std::vector<OrderBookEntry>& entries, long long intervalSeconds)
{
    OHLCTable table;

    // parse timestamps once
    std::vector<std::pair<long long, double>> points;
    points.reserve(entries.size());
    long long earliest = 0;
    for (const OrderBookEntry& e : entries)
    {
        long long t = 0;
        if (!DateTimeUtils::parse(e.timestamp, t))
        {
            continue;
        }
        if (points.empty() || t < earliest)
        {
            earliest = t;
        }
        points.emplace_back(t, e.price);
    }
    if (points.empty())
    {
        return table;
    }

    // anchor daily buckets at midnight
    long long anchor = (intervalSeconds >= DAILY)
                           ? DateTimeUtils::startOfDay(earliest)
                           : earliest - (earliest % 60);

    // group points by bucket
    long long currentBucket = -1;
    for (const auto& [t, price] : points)
    {
        long long bucket = anchor + ((t - anchor) / intervalSeconds) * intervalSeconds;
        if (table.rows.empty() || bucket != currentBucket)
        {
            table.rows.emplace_back(bucket, price);
            currentBucket = bucket;
        }
        else
        {
            table.rows.back().addPrice(price);
        }
    }
    return table;
}

// print aligned OHLC table
void OHLCTable::print(std::ostream& os) const
{
    // table header
    os << std::left << std::setw(18) << "Date & Time" << std::right
       << std::setw(16) << "Open" << std::setw(16) << "High" << std::setw(16)
       << "Low" << std::setw(16) << "Close" << "\n";
    os << std::string(82, '-') << "\n";
    os << std::fixed << std::setprecision(8);
    // output each row
    for (const OHLCEntry& r : rows)
    {
        os << std::left << std::setw(18) << r.getLabel() << std::right
           << std::setw(16) << r.open << std::setw(16) << r.high << std::setw(16)
           << r.low << std::setw(16) << r.close << "\n";
    }
    os << std::defaultfloat;
}
