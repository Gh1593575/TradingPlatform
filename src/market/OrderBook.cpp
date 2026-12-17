#include "market/OrderBook.h"
#include "io/CSVReader.h"
#include "io/DateTimeUtils.h"
#include <algorithm>
#include <stdexcept>

OrderBook::OrderBook(const std::string& filename)
{
    orders = CSVReader::readCSV(filename);

    // one pass over the market data to collect products, mean prices and the time span
    for (const OrderBookEntry& e : orders)
    {
        products.insert(e.product);
        PriceStats& stats = priceStats[e.product];
        stats.priceSum += e.price;
        stats.count++;
        if (firstTimestamp.empty() || e.timestamp < firstTimestamp) firstTimestamp = e.timestamp;
        if (lastTimestamp.empty() || e.timestamp > lastTimestamp) lastTimestamp = e.timestamp;
    }
}

std::vector<std::string> OrderBook::getKnownProducts() const
{
    return std::vector<std::string>(products.begin(), products.end());
}

bool OrderBook::isKnownProduct(const std::string& product) const
{
    return products.count(product) > 0;
}

std::vector<OrderBookEntry> OrderBook::getOrders(OrderBookType type,
                                                 const std::string& product,
                                                 std::optional<long long> from,
                                                 std::optional<long long> to) const
{
    std::vector<OrderBookEntry> result;
    const bool filterByTime = from.has_value() || to.has_value();

    for (const OrderBookEntry& e : orders)
    {
        if (e.orderType != type || e.product != product) continue;
        if (filterByTime)
        {
            long long t;
            if (!DateTimeUtils::parse(e.timestamp, t)) continue;
            if (from.has_value() && t < *from) continue;
            if (to.has_value() && t > *to) continue;
        }
        result.push_back(e);
    }
    return result;
}

void OrderBook::addEntries(std::vector<OrderBookEntry> newEntries)
{
    if (newEntries.empty()) return;
    std::stable_sort(newEntries.begin(), newEntries.end(), OrderBookEntry::compareByTimestamp);
    size_t oldSize = orders.size();
    orders.insert(orders.end(), newEntries.begin(), newEntries.end());
    // both halves are sorted, so a merge is much cheaper than re-sorting ~1M rows
    std::inplace_merge(orders.begin(), orders.begin() + oldSize, orders.end(),
                       OrderBookEntry::compareByTimestamp);
}

double OrderBook::getMeanPrice(const std::string& product) const
{
    auto it = priceStats.find(product);
    if (it == priceStats.end() || it->second.count == 0) return 0;
    return it->second.priceSum / static_cast<double>(it->second.count);
}

double OrderBook::getUsdtValue(const std::string& product, double price, double amount) const
{
    std::string quote = OrderBookEntry::quoteCurrency(product);
    if (quote == "USDT") return price * amount;

    // e.g. quote = BTC -> use the dataset's average BTC/USDT price as the exchange rate
    double rate = getMeanPrice(quote + "/USDT");
    if (rate <= 0) throw std::runtime_error("No USDT exchange rate available for " + quote);
    return price * amount * rate;
}
