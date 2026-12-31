#include "trading/Simulator.h"
#include "io/DateTimeUtils.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr double DECIMAL_SCALE = 1e8;
constexpr double MIN_VALUE = 1e-8;
constexpr double DAILY_DRIFT_LIMIT = 0.01;
constexpr double BASE_SPREAD = 0.002;
constexpr double EXTRA_SPREAD = 0.01;
constexpr double MIN_TRADE_USDT = 50.0;
constexpr double MAX_TRADE_USDT = 500.0;
constexpr double MARKET_OPEN_SEC = 9 * 3600;
constexpr double MARKET_CLOSE_SEC = 17 * 3600 - 1;
}

// store references and seed RNG
Simulator::Simulator(const OrderBook& sourceOrderBook, TradingLog& sourceTradingLog)
    : orderBook(sourceOrderBook),
      tradingLog(sourceTradingLog),
      rng(std::random_device{}())
{
}

double Simulator::randomBetween(double lo, double hi)
{
    std::uniform_real_distribution<double> dist(lo, hi);
    return dist(rng);
}

// dataset uses 8 decimal places
double Simulator::round8(double value)
{
    return std::round(value * DECIMAL_SCALE) / DECIMAL_SCALE;
}

// create 5-day ask/bid trade plan
std::vector<TradeRecord> Simulator::generatePlan(const std::string& username)
{
    std::vector<TradeRecord> plan;

    // continue the dataset's timeline
    long long lastEpoch = 0;
    DateTimeUtils::parse(orderBook.getLastMarketTimestamp(), lastEpoch);
    lastEpoch = std::max(lastEpoch, tradingLog.getLastSimulatedEpoch());
    long long firstDay = DateTimeUtils::startOfDay(lastEpoch) + DateTimeUtils::SECONDS_PER_DAY;

    for (const std::string& product : orderBook.getKnownProducts())
    {
        double meanPrice = orderBook.getMeanPrice(product);
        if (meanPrice <= 0)
        {
            continue;
        }
        double usdtPerUnit = orderBook.getUsdtValue(product, 1.0, 1.0);

        double drift = 0;
        for (int day = 0; day < NUM_DAYS; ++day)
        {
            // daily random walk drift
            drift += randomBetween(-DAILY_DRIFT_LIMIT, DAILY_DRIFT_LIMIT);
            double reference = meanPrice * (1.0 + drift);

            for (int side = 0; side < 2; ++side)
            {
                OrderBookType type = (side == 0) ? OrderBookType::ask : OrderBookType::bid;

                // spread around reference price
                double edge = BASE_SPREAD + randomBetween(0.0, EXTRA_SPREAD);
                double price = reference * (type == OrderBookType::ask ? 1.0 + edge : 1.0 - edge);
                price = std::max(round8(price), MIN_VALUE);

                // size trade at 50-500 USDT
                double targetValue = randomBetween(MIN_TRADE_USDT, MAX_TRADE_USDT);
                double amount = std::max(round8(targetValue / (price * usdtPerUnit)), MIN_VALUE);

                // pick time during market hours
                long long secondsInDay = static_cast<long long>(randomBetween(MARKET_OPEN_SEC, MARKET_CLOSE_SEC));
                int micros = static_cast<int>(randomBetween(0, 999999));
                std::string timestamp = DateTimeUtils::formatDataset(
                    firstDay + day * DateTimeUtils::SECONDS_PER_DAY + secondsInDay, micros);

                TradeRecord r;
                r.timestamp = timestamp;
                r.product = product;
                r.type = type;
                r.price = price;
                r.amount = amount;
                r.username = username;
                r.source = "SIM";
                r.valueUsdt = orderBook.getUsdtValue(product, price, amount);
                r.balanceAfter = 0;
                plan.push_back(r);
            }
        }
    }

    // sort chronologically
    std::stable_sort(plan.begin(), plan.end(),
                     [](const TradeRecord& a, const TradeRecord& b)
                     {
                         return a.timestamp < b.timestamp;
                     });
    return plan;
}

// compute lowest balance dip
double Simulator::calculateShortfall(const std::vector<TradeRecord>& plan, double startingBalance)
{
    double running = startingBalance;
    double lowest = running;
    for (const TradeRecord& t : plan)
    {
        running += (t.type == OrderBookType::ask) ? t.valueUsdt : -t.valueUsdt;
        lowest = std::min(lowest, running);
    }
    if (lowest >= 0)
    {
        return 0;
    }
    // round up to whole cents
    return std::ceil(-lowest * 100.0) / 100.0;
}

// execute trades, skipping unaffordable ones
SimulationResult Simulator::execute(std::vector<TradeRecord>& plan, Wallet& wallet)
{
    SimulationResult result;
    for (TradeRecord& t : plan)
    {
        bool isBid = (t.type == OrderBookType::bid);
        double signedValue = isBid ? -t.valueUsdt : t.valueUsdt;

        // skip bids wallet cannot cover
        if (!wallet.applyTrade(signedValue, isBid ? "TRADE_BID" : "TRADE_ASK", "SIM " + t.product))
        {
            result.skipped.push_back(t);
            continue;
        }
        t.balanceAfter = wallet.getBalance();
        tradingLog.append(t);
        result.executed.push_back(t);
    }
    return result;
}
