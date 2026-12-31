#pragma once

#include "market/OrderBook.h"
#include "trading/TradingLog.h"
#include "trading/Wallet.h"
#include <random>
#include <string>
#include <vector>

// simulation outcome summary
struct SimulationResult
{
    std::vector<TradeRecord> executed;
    std::vector<TradeRecord> skipped;
};

// simulated trade generator
class Simulator
{
public:
    // days per simulation run
    static const int NUM_DAYS = 5;

    // wire up book and log
    Simulator(const OrderBook& sourceOrderBook, TradingLog& sourceTradingLog);

    // generate chronological trade plan
    std::vector<TradeRecord> generatePlan(const std::string& username);
    // extra USDT needed to finish
    static double calculateShortfall(const std::vector<TradeRecord>& plan, double startingBalance);
    // run plan against wallet
    SimulationResult execute(std::vector<TradeRecord>& plan, Wallet& wallet);

private:
    const OrderBook& orderBook;
    TradingLog& tradingLog;
    // 64-bit Mersenne Twister RNG
    std::mt19937_64 rng;

    // uniform random in [lo, hi]
    double randomBetween(double lo, double hi);
    // round to 8 decimal places
    static double round8(double value);
};
