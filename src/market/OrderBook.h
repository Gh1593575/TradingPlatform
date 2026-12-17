#pragma once

#include "market/OrderBookEntry.h"
#include <string>
#include <vector>
#include <map>
#include <set>
#include <optional>

/**
 * Holds all trading data in memory: the (read-only) market CSV plus any
 * user trades added during the session. The market file itself is never modified.
 */
class OrderBook
{
    public:
        /** Constructs the order book by reading the market CSV file */
        explicit OrderBook(const std::string& marketFile);

        /** Number of entries held (market + user trades) */
        size_t size() const { return orders.size(); }

        /** All products found in the market dataset, alphabetically */
        std::vector<std::string> getKnownProducts() const;
        bool isKnownProduct(const std::string& product) const;

        /** Orders matching the type and product, optionally limited to [from, to] (epoch seconds, inclusive) */
        std::vector<OrderBookEntry> getOrders(OrderBookType type,
                                              const std::string& product,
                                              std::optional<long long> from = std::nullopt,
                                              std::optional<long long> to = std::nullopt) const;

        /** Adds entries (e.g. new user trades) keeping the book sorted by timestamp */
        void addEntries(std::vector<OrderBookEntry> newEntries);

        /** Mean price of the product over the market dataset (0 if unknown) */
        double getMeanPrice(const std::string& product) const;

        /** Value of price*amount converted to USDT, using the dataset's mean BTC/USDT rate
         *  when the product is quoted in BTC. Throws std::runtime_error if no rate exists. */
        double getUsdtValue(const std::string& product, double price, double amount) const;

        /** First/last timestamp strings of the market dataset */
        std::string getFirstMarketTimestamp() const { return firstTimestamp; }
        std::string getLastMarketTimestamp() const { return lastTimestamp; }

    private:
        struct PriceStats
        {
            double priceSum = 0;
            long long count = 0;
        };

        std::vector<OrderBookEntry> orders;
        std::map<std::string, PriceStats> priceStats;
        std::set<std::string> products;
        std::string firstTimestamp;
        std::string lastTimestamp;
};
