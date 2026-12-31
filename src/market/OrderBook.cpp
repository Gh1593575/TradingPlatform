#include "market/OrderBook.h"
#include "io/CSVReader.h"
#include "io/DateTimeUtils.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

// read CSV and index orders
OrderBook::OrderBook(const std::string& marketFile)
{
    std::vector<OrderBookEntry> loaded = CSVReader::readCSV(marketFile);
    totalOrders = loaded.size();

    // collect products, means, time span
    for (OrderBookEntry& e : loaded)
    {
        PriceStats& stats = priceStats[e.product];
        stats.priceSum += e.price;
        stats.count++;
        if (firstTimestamp.empty() || e.timestamp < firstTimestamp)
        {
            firstTimestamp = e.timestamp;
        }
        if (lastTimestamp.empty() || e.timestamp > lastTimestamp)
        {
            lastTimestamp = e.timestamp;
        }
        ordersByProduct[e.product].push_back(std::move(e));
    }
}

std::vector<std::string> OrderBook::getKnownProducts() const
{
    std::vector<std::string> names;
    names.reserve(ordersByProduct.size());
    for (const auto& [product, list] : ordersByProduct)
    {
        names.push_back(product);
    }
    return names;
}

bool OrderBook::isKnownProduct(const std::string& product) const
{
    return ordersByProduct.count(product) > 0;
}

// filter indexed product orders
std::vector<OrderBookEntry> OrderBook::getOrders(OrderBookType type,
                                                 const std::string& product,
                                                 std::optional<long long> from,
                                                 std::optional<long long> to) const
{
    std::vector<OrderBookEntry> result;
    auto it = ordersByProduct.find(product);
    if (it == ordersByProduct.end())
    {
        return result;
    }

    const bool filterByTime = from.has_value() || to.has_value();
    for (const OrderBookEntry& e : it->second)
    {
        if (e.orderType != type)
        {
            continue;
        }
        if (filterByTime)
        {
            long long t = 0;
            if (!DateTimeUtils::parse(e.timestamp, t))
            {
                continue;
            }
            if (from.has_value() && t < *from)
            {
                continue;
            }
            if (to.has_value() && t > *to)
            {
                continue;
            }
        }
        result.push_back(e);
    }
    return result;
}

// insert entries keeping sorted order
void OrderBook::addEntries(std::vector<OrderBookEntry> newEntries)
{
    if (newEntries.empty())
    {
        return;
    }
    totalOrders += newEntries.size();

    std::map<std::string, std::vector<OrderBookEntry>> grouped;
    for (OrderBookEntry& e : newEntries)
    {
        grouped[e.product].push_back(std::move(e));
    }

    for (auto& [product, incoming] : grouped)
    {
        std::stable_sort(incoming.begin(), incoming.end(), OrderBookEntry::compareByTimestamp);
        std::vector<OrderBookEntry>& target = ordersByProduct[product];
        size_t oldSize = target.size();
        target.insert(target.end(), incoming.begin(), incoming.end());
        // merge two sorted halves
        std::inplace_merge(target.begin(), target.begin() + oldSize, target.end(),
                           OrderBookEntry::compareByTimestamp);
    }
}

double OrderBook::getMeanPrice(const std::string& product) const
{
    auto it = priceStats.find(product);
    if (it == priceStats.end() || it->second.count == 0)
    {
        return 0;
    }
    return it->second.priceSum / static_cast<double>(it->second.count);
}

// convert order value to USDT
double OrderBook::getUsdtValue(const std::string& product, double price, double amount) const
{
    std::string quote = OrderBookEntry::quoteCurrency(product);
    if (quote == "USDT")
    {
        return price * amount;
    }

    // use mean BTC/USDT exchange rate
    double rate = getMeanPrice(quote + "/USDT");
    if (rate <= 0)
    {
        throw std::runtime_error("No USDT exchange rate available for " + quote);
    }
    return price * amount * rate;
}
