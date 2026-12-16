#pragma once

#include <string>

enum class OrderBookType{bid, ask, unknown};

/** One row of trading data: a bid or an ask for a product at a time. */
class OrderBookEntry
{
    public:
        OrderBookEntry( double _price,
                        double _amount,
                        std::string _timestamp,
                        std::string _product,
                        OrderBookType _orderType,
                        std::string username = "dataset");

        static OrderBookType stringToOrderBookType(const std::string& s);
        static std::string orderBookTypeToString(OrderBookType type);

        /** "ETH/BTC" -> "BTC" (the currency the price is quoted in) */
        static std::string quoteCurrency(const std::string& product);

        static bool compareByTimestamp(const OrderBookEntry& e1, const OrderBookEntry& e2)
        {
            return e1.timestamp < e2.timestamp;
        }

        double price;
        double amount;
        std::string timestamp;
        std::string product;
        OrderBookType orderType;
        std::string username;
};
