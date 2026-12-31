#pragma once

#include "market/OHLCEntry.h"
#include "market/OrderBookEntry.h"
#include <ostream>
#include <vector>

// OHLC summary table
class OHLCTable
{
public:
    // interval sizes in seconds
    static const long long FIVE_MINS = 300;
    static const long long TEN_MINS = 600;
    static const long long SIXTY_MINS = 3600;
    static const long long FOUR_HOURS = 14400;
    static const long long DAILY = 86400;

    // group entries into buckets
    static OHLCTable build(const std::vector<OrderBookEntry>& entries, long long intervalSeconds);

    // number of rows
    size_t size() const
    {
        return rows.size();
    }

    // true when empty
    bool empty() const
    {
        return rows.empty();
    }

    // print formatted table
    void print(std::ostream& os) const;

private:
    std::vector<OHLCEntry> rows;
};
