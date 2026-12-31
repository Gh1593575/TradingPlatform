#pragma once

#include "market/OrderBookEntry.h"
#include <map>
#include <optional>
#include <string>
#include <vector>

// in-memory order book
class OrderBook
{
public:
    // load market CSV file
    explicit OrderBook(const std::string& marketFile);

    // total entries stored
    size_t size() const
    {
        return totalOrders;
    }

    // sorted list of products
    std::vector<std::string> getKnownProducts() const;
    // check if product exists
    bool isKnownProduct(const std::string& product) const;
    // query orders with optional range
    std::vector<OrderBookEntry> getOrders(OrderBookType type,
                                          const std::string& product,
                                          std::optional<long long> from = std::nullopt,
                                          std::optional<long long> to = std::nullopt) const;
    // merge new sorted entries
    void addEntries(std::vector<OrderBookEntry> newEntries);
    // average market price
    double getMeanPrice(const std::string& product) const;
    // order value in USDT
    double getUsdtValue(const std::string& product, double price, double amount) const;

    // first dataset timestamp
    std::string getFirstMarketTimestamp() const
    {
        return firstTimestamp;
    }

    // last dataset timestamp
    std::string getLastMarketTimestamp() const
    {
        return lastTimestamp;
    }

private:
    // running price totals
    struct PriceStats
    {
        double priceSum = 0;
        long long count = 0;
    };

    // orders indexed by product
    std::map<std::string, std::vector<OrderBookEntry>> ordersByProduct;
    std::map<std::string, PriceStats> priceStats;
    size_t totalOrders = 0;
    std::string firstTimestamp;
    std::string lastTimestamp;
};
