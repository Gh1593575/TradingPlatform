#include "market/OrderBookEntry.h"
#include <utility>

// move strings to avoid copies
OrderBookEntry::OrderBookEntry(double entryPrice,
                               double entryAmount,
                               std::string entryTimestamp,
                               std::string entryProduct,
                               OrderBookType entryType,
                               std::string entryUsername)
    : price(entryPrice),
      amount(entryAmount),
      timestamp(std::move(entryTimestamp)),
      product(std::move(entryProduct)),
      orderType(entryType),
      username(std::move(entryUsername))
{
}

// parse ask/bid string
OrderBookType OrderBookEntry::stringToOrderBookType(const std::string& s)
{
    if (s == "ask")
    {
        return OrderBookType::ask;
    }
    if (s == "bid")
    {
        return OrderBookType::bid;
    }
    // unknown order type fallback
    return OrderBookType::unknown;
}

// enum to printable text
std::string OrderBookEntry::orderBookTypeToString(OrderBookType type)
{
    if (type == OrderBookType::ask)
    {
        return "ask";
    }
    if (type == OrderBookType::bid)
    {
        return "bid";
    }
    // fallback for unknown
    return "unknown";
}

// currency after the slash
std::string OrderBookEntry::quoteCurrency(const std::string& product)
{
    size_t slash = product.find('/');
    // no slash found
    if (slash == std::string::npos)
    {
        return "";
    }
    return product.substr(slash + 1);
}
