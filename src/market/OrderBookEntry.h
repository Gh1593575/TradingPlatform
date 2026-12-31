#pragma once

#include <string>

// bid or ask side
enum class OrderBookType
{
    bid,
    ask,
    unknown
};

// one order book row
class OrderBookEntry
{
public:
    // construct an order entry
    OrderBookEntry(double entryPrice,
                   double entryAmount,
                   std::string entryTimestamp,
                   std::string entryProduct,
                   OrderBookType entryType,
                   std::string entryUsername = "dataset");

    // string to enum
    static OrderBookType stringToOrderBookType(const std::string& s);
    // enum to string
    static std::string orderBookTypeToString(OrderBookType type);
    // quote currency after slash
    static std::string quoteCurrency(const std::string& product);

    // sort helper by timestamp
    static bool compareByTimestamp(const OrderBookEntry& e1, const OrderBookEntry& e2)
    {
        return e1.timestamp < e2.timestamp;
    }

    double price = 0;
    double amount = 0;
    std::string timestamp;
    std::string product;
    OrderBookType orderType = OrderBookType::unknown;
    std::string username;
};
