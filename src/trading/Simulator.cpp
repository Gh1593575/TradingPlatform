#include "trading/Simulator.h"
#include "io/DateTimeUtils.h"
#include <algorithm>
#include <cmath>

Simulator::Simulator(const OrderBook& ob, const TradingLog& log)
: orderBook(ob), tradingLog(log), rng(std::random_device{}())
{
}

double Simulator::randomBetween(double lo, double hi)
{
    std::uniform_real_distribution<double> dist(lo, hi);
    return dist(rng);
}

double Simulator::round8(double value)
{
    return std::round(value * 1e8) / 1e8; // the dataset uses up to 8 decimal places
}

std::vector<TradeRecord> Simulator::generatePlan(const std::string& username)
{
    std::vector<TradeRecord> plan;

    // --- Handling the date gap (2020 data vs a 2026 system clock) ---
    // Simulated trades continue the dataset's own timeline: they start on the day after the
    // last market record (or after the last earlier simulated trade). Real system time is
    // therefore not used, so the OHLC tables show one continuous, comparable history.
    long long lastEpoch = 0;
    DateTimeUtils::parse(orderBook.getLastMarketTimestamp(), lastEpoch);
    lastEpoch = std::max(lastEpoch, tradingLog.getLastSimulatedEpoch());
    long long firstDay = DateTimeUtils::startOfDay(lastEpoch) + DateTimeUtils::SECONDS_PER_DAY;

    for (const std::string& product : orderBook.getKnownProducts())
    {
        double meanPrice = orderBook.getMeanPrice(product);
        if (meanPrice <= 0) continue;
        double usdtPerUnit = orderBook.getUsdtValue(product, 1.0, 1.0); // USDT value of price 1 x amount 1

        double drift = 0; // cumulative random-walk move of the "fair" price from day to day
        for (int day = 0; day < NUM_DAYS; ++day)
        {
            drift += randomBetween(-0.01, 0.01);                // +/-1% move per day
            double reference = meanPrice * (1.0 + drift);

            for (int side = 0; side < 2; ++side)
            {
                OrderBookType type = (side == 0) ? OrderBookType::ask : OrderBookType::bid;

                // Asks are priced slightly ABOVE the reference, bids slightly BELOW it:
                // a 0.2% base spread plus 0-1% random noise.
                double edge = 0.002 + randomBetween(0.0, 0.01);
                double price = reference * (type == OrderBookType::ask ? 1.0 + edge : 1.0 - edge);
                price = std::max(round8(price), 1e-8);

                // Trade size is chosen by VALUE (50-500 USDT) so that DOGE, ETH and BTC trades
                // are all of a similar, affordable size, then converted to an amount.
                double targetValue = randomBetween(50.0, 500.0);
                double amount = std::max(round8(targetValue / (price * usdtPerUnit)), 1e-8);

                // random time of day between 09:00:00 and 16:59:59
                long long secondsInDay = static_cast<long long>(randomBetween(9 * 3600, 17 * 3600 - 1));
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
                r.balanceAfter = 0; // filled in when executed
                plan.push_back(r);
            }
        }
    }

    // execute in chronological order, like real trading would happen
    std::stable_sort(plan.begin(), plan.end(),
        [](const TradeRecord& a, const TradeRecord& b) { return a.timestamp < b.timestamp; });
    return plan;
}

double Simulator::calculateShortfall(const std::vector<TradeRecord>& plan, double startingBalance)
{
    double running = startingBalance;
    double lowest = running;
    for (const TradeRecord& t : plan)
    {
        running += (t.type == OrderBookType::ask) ? t.valueUsdt : -t.valueUsdt;
        lowest = std::min(lowest, running);
    }
    if (lowest >= 0) return 0;
    return std::ceil(-lowest * 100.0) / 100.0; // round up to whole cents
}

SimulationResult Simulator::execute(std::vector<TradeRecord>& plan, Wallet& wallet)
{
    SimulationResult result;
    for (TradeRecord& t : plan)
    {
        bool isBid = (t.type == OrderBookType::bid);
        double signedValue = isBid ? -t.valueUsdt : t.valueUsdt;

        // Insufficient funds: the wallet refuses the bid, we record it as skipped and carry on.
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
