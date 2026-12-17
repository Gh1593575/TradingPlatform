#include "trading/TradingLog.h"
#include "io/CSVReader.h"
#include "io/CSVWriter.h"
#include "io/DateTimeUtils.h"
#include <algorithm>
#include <exception>

const std::string TradingLog::HEADER =
    "timestamp,product,order_type,price,amount,username,source,value_usdt,balance_after";

TradingLog::TradingLog(const std::string& f) : file(f) {}

void TradingLog::append(const TradeRecord& r) const
{
    CSVWriter::appendRow(file, HEADER,
        {r.timestamp, r.product, OrderBookEntry::orderBookTypeToString(r.type),
         CSVWriter::num(r.price), CSVWriter::num(r.amount), r.username, r.source,
         CSVWriter::num(r.valueUsdt), CSVWriter::num(r.balanceAfter)});
}

std::vector<TradeRecord> TradingLog::loadAll() const
{
    std::vector<TradeRecord> records;
    for (const auto& row : CSVReader::readRows(file, true))
    {
        if (row.size() != 9) continue;
        OrderBookType type = OrderBookEntry::stringToOrderBookType(row[2]);
        if (type == OrderBookType::unknown) continue;
        try
        {
            records.push_back({row[0], row[1], type, std::stod(row[3]), std::stod(row[4]),
                               row[5], row[6], std::stod(row[7]), std::stod(row[8])});
        }
        catch (const std::exception&) { /* skip damaged row */ }
    }
    return records;
}

std::vector<TradeRecord> TradingLog::loadForUser(const std::string& username) const
{
    std::vector<TradeRecord> mine;
    for (const TradeRecord& r : loadAll())
    {
        if (r.username == username) mine.push_back(r);
    }
    return mine;
}

long long TradingLog::getLastSimulatedEpoch() const
{
    long long latest = -1;
    for (const TradeRecord& r : loadAll())
    {
        long long t;
        if (r.source == "SIM" && DateTimeUtils::parse(r.timestamp, t) && t > latest) latest = t;
    }
    return latest;
}

OrderBookEntry TradingLog::toOrderBookEntry(const TradeRecord& r)
{
    return OrderBookEntry{r.price, r.amount, r.timestamp, r.product, r.type, r.username};
}

std::map<std::string, ActivityStats> TradingLog::summarise(const std::vector<TradeRecord>& records,
                                                            const std::string& productFilter,
                                                            std::optional<long long> from,
                                                            std::optional<long long> to)
{
    std::map<std::string, ActivityStats> result;
    for (const TradeRecord& r : records)
    {
        if (!productFilter.empty() && r.product != productFilter) continue;
        if (from.has_value() || to.has_value())
        {
            long long t;
            if (!DateTimeUtils::parse(r.timestamp, t)) continue;
            if (from.has_value() && t < *from) continue;
            if (to.has_value() && t > *to) continue;
        }
        ActivityStats& s = result[r.product];
        if (r.type == OrderBookType::ask) { s.asks++; s.earned += r.valueUsdt; }
        else                              { s.bids++; s.spent  += r.valueUsdt; }
    }
    return result;
}
