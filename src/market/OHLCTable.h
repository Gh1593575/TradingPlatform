#pragma once

#include "market/OHLCEntry.h"
#include "market/OrderBookEntry.h"
#include <vector>
#include <string>
#include <ostream>

/**
 * A collection of OHLCEntry objects: the summary table for one product and one
 * side (asks or bids). Built from time-ordered OrderBookEntry rows.
 */
class OHLCTable
{
    public:
        static const long long FIVE_MINS = 300;
        static const long long TEN_MINS = 600;
        static const long long SIXTY_MINS = 3600;
        static const long long FOUR_HOURS = 14400;
        static const long long DAILY = 86400;

        /** Groups the entries into buckets of intervalSeconds.
         *  Sub-daily buckets start at the first record's minute (11:57, 12:02, ...);
         *  daily buckets start at midnight. Empty buckets are skipped. */
        static OHLCTable build(const std::vector<OrderBookEntry>& entries, long long intervalSeconds);

        size_t size() const { return rows.size(); }
        bool empty() const { return rows.empty(); }
        const OHLCEntry& at(size_t i) const { return rows.at(i); }
        const std::vector<OHLCEntry>& getRows() const { return rows; }

        /** Pretty-prints the table */
        void print(std::ostream& os) const;

    private:
        std::vector<OHLCEntry> rows;
};
