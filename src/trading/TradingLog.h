#pragma once

#include "market/OrderBookEntry.h"
#include <map>
#include <optional>
#include <string>
#include <vector>

// one row in USERS_TRADING.CSV
struct TradeRecord
{
    std::string timestamp;
    std::string product;
    OrderBookType type = OrderBookType::unknown;
    double price = 0;
    double amount = 0;
    std::string username;
    std::string source;
    double valueUsdt = 0;
    double balanceAfter = 0;
};

// per-product totals
struct ActivityStats
{
    int asks = 0;
    int bids = 0;
    double spent = 0;
    double earned = 0;
};

// persistent CSV trade history
class TradingLog
{
public:
    // load CSV log into cache
    explicit TradingLog(const std::string& logFile = "data/users/USERS_TRADING.CSV");

    // append trade and cache it
    void append(const TradeRecord& record);
    // return cached trade records
    const std::vector<TradeRecord>& loadAll() const;
    // load trades for one user
    std::vector<TradeRecord> loadForUser(const std::string& username) const;
    // latest simulated trade time
    long long getLastSimulatedEpoch() const;

    // convert trade to OrderBookEntry
    static OrderBookEntry toOrderBookEntry(const TradeRecord& record);
    // totals per product with filters
    static std::map<std::string, ActivityStats> summarise(const std::vector<TradeRecord>& records,
                                                          const std::string& productFilter,
                                                          std::optional<long long> from,
                                                          std::optional<long long> to);

private:
    std::string file;
    std::vector<TradeRecord> records;
    static const std::string HEADER;

    // populate cache from CSV
    void load();
};
