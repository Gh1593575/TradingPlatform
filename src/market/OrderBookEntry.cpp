#include "market/OrderBookEntry.h"

OrderBookEntry::OrderBookEntry( double _price,
                                double _amount,
                                std::string _timestamp,
                                std::string _product,
                                OrderBookType _orderType,
                                std::string _username)
: price(_price),
  amount(_amount),
  timestamp(_timestamp),
  product(_product),
  orderType(_orderType),
  username(_username)
{
}

OrderBookType OrderBookEntry::stringToOrderBookType(const std::string& s)
{
    if (s == "ask") return OrderBookType::ask;
    if (s == "bid") return OrderBookType::bid;
    return OrderBookType::unknown;
}

std::string OrderBookEntry::orderBookTypeToString(OrderBookType type)
{
    if (type == OrderBookType::ask) return "ask";
    if (type == OrderBookType::bid) return "bid";
    return "unknown";
}

std::string OrderBookEntry::quoteCurrency(const std::string& product)
{
    size_t slash = product.find('/');
    if (slash == std::string::npos) return "";
    return product.substr(slash + 1);
}
