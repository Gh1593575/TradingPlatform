#include "trading/TradingLog.h"
#include "io/CSVReader.h"
#include "io/CSVWriter.h"
#include "io/DateTimeUtils.h"
#include <exception>

const std::string TradingLog::HEADER =
    "timestamp,product,order_type,price,amount,username,source,value_usdt,balance_after";

TradingLog::TradingLog(const std::string& logFile) : file(logFile)
{
    load();
}

// read and parse CSV rows
void TradingLog::load()
{
    records.clear();
    for (const auto& row : CSVReader::readRows(file, true))
    {
        if (row.size() != 9)
        {
            continue;
        }
        OrderBookType type = OrderBookEntry::stringToOrderBookType(row[2]);
        if (type == OrderBookType::unknown)
        {
            continue;
        }
        try
        {
            records.push_back({row[0], row[1], type, std::stod(row[3]), std::stod(row[4]),
                               row[5], row[6], std::stod(row[7]), std::stod(row[8])});
        }
        catch (const std::exception&)
        {
            // skip bad rows
        }
    }
}

// write to disk before caching
void TradingLog::append(const TradeRecord& record)
{
    CSVWriter::appendRow(file, HEADER,
                         {record.timestamp, record.product,
                          OrderBookEntry::orderBookTypeToString(record.type),
                          CSVWriter::num(record.price), CSVWriter::num(record.amount),
                          record.username, record.source,
                          CSVWriter::num(record.valueUsdt), CSVWriter::num(record.balanceAfter)});
    records.push_back(record);
}

const std::vector<TradeRecord>& TradingLog::loadAll() const
{
    return records;
}

std::vector<TradeRecord> TradingLog::loadForUser(const std::string& username) const
{
    std::vector<TradeRecord> mine;
    for (const TradeRecord& r : records)
    {
        if (r.username == username)
        {
            mine.push_back(r);
        }
    }
    return mine;
}

long long TradingLog::getLastSimulatedEpoch() const
{
    long long latest = -1;
    for (const TradeRecord& r : records)
    {
        long long t = 0;
        if (r.source == "SIM" && DateTimeUtils::parse(r.timestamp, t) && t > latest)
        {
            latest = t;
        }
    }
    return latest;
}

OrderBookEntry TradingLog::toOrderBookEntry(const TradeRecord& record)
{
    return OrderBookEntry{record.price, record.amount, record.timestamp,
                          record.product, record.type, record.username};
}

// summarize activity per product
std::map<std::string, ActivityStats> TradingLog::summarise(const std::vector<TradeRecord>& records,
                                                           const std::string& productFilter,
                                                           std::optional<long long> from,
                                                           std::optional<long long> to)
{
    std::map<std::string, ActivityStats> result;
    for (const TradeRecord& r : records)
    {
        if (!productFilter.empty() && r.product != productFilter)
        {
            continue;
        }
        // optional time filter
        if (from.has_value() || to.has_value())
        {
            long long t = 0;
            if (!DateTimeUtils::parse(r.timestamp, t))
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
        ActivityStats& s = result[r.product];
        if (r.type == OrderBookType::ask)
        {
            s.asks++;
            s.earned += r.valueUsdt;
        }
        else
        {
            s.bids++;
            s.spent += r.valueUsdt;
        }
    }
    return result;
}
