#pragma once

#include "market/OrderBookEntry.h"
#include <string>
#include <vector>
#include <map>
#include <optional>

/** One user trade (one row of USERS_TRADING.CSV). */
struct TradeRecord
{
    std::string timestamp;   // same format as the market CSV
    std::string product;
    OrderBookType type;      // ask or bid
    double price;
    double amount;
    std::string username;
    std::string source;      // "MANUAL" (typed in by the user) or "SIM" (simulation)
    double valueUsdt;        // price * amount converted to USDT
    double balanceAfter;     // wallet balance after the trade
};

/** Counts and money totals used by the activity summary. */
struct ActivityStats
{
    int asks = 0;
    int bids = 0;
    double spent = 0;   // USDT spent on bids
    double earned = 0;  // USDT received from asks
};

/**
 * TASK 3 / 4: the persistent trading history.
 * USERS_TRADING.CSV columns:
 *   timestamp,product,order_type,price,amount,username,source,value_usdt,balance_after
 * The first five columns are identical to the market dataset format.
 */
class TradingLog
{
    public:
        explicit TradingLog(const std::string& file = "data/users/USERS_TRADING.CSV");

        /** Appends one trade to the file */
        void append(const TradeRecord& record) const;

        std::vector<TradeRecord> loadAll() const;
        std::vector<TradeRecord> loadForUser(const std::string& username) const;

        /** Latest date (epoch seconds) of any simulated trade, or -1 if none exist */
        long long getLastSimulatedEpoch() const;

        /** Converts a trade into an order-book row so it appears in OHLC summaries */
        static OrderBookEntry toOrderBookEntry(const TradeRecord& record);

        /** Per-product activity totals for the records matching the optional filters */
        static std::map<std::string, ActivityStats> summarise(const std::vector<TradeRecord>& records,
                                                               const std::string& productFilter,
                                                               std::optional<long long> from,
                                                               std::optional<long long> to);

    private:
        std::string file;
        static const std::string HEADER;
};
