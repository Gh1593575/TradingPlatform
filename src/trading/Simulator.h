#pragma once

#include "market/OrderBook.h"
#include "trading/TradingLog.h"
#include "trading/Wallet.h"
#include <vector>
#include <string>
#include <random>

/** Outcome of running a simulation. */
struct SimulationResult
{
    std::vector<TradeRecord> executed;
    std::vector<TradeRecord> skipped;   // bids the wallet could not afford
};

/**
 * TASK 4: generates and executes simulated trades.
 * For every product in the market data it creates FIVE asks and FIVE bids,
 * spread over FIVE consecutive dates that follow the last record.
 */
class Simulator
{
    public:
        static const int NUM_DAYS = 5;

        Simulator(const OrderBook& orderBook, const TradingLog& tradingLog);

        /** Builds the (not yet executed) trades, sorted by time */
        std::vector<TradeRecord> generatePlan(const std::string& username);

        /** How much extra money would be needed for EVERY trade in the plan to succeed
         *  (asks add money, bids take it, processed in time order). 0 if the balance is enough. */
        static double calculateShortfall(const std::vector<TradeRecord>& plan, double startingBalance);

        /** Runs the plan against the wallet; trades that cannot be afforded are skipped, not fatal.
         *  Executed trades are appended to USERS_TRADING.CSV and the wallet files. */
        SimulationResult execute(std::vector<TradeRecord>& plan, Wallet& wallet);

    private:
        const OrderBook& orderBook;
        const TradingLog& tradingLog;
        std::mt19937_64 rng;

        double randomBetween(double lo, double hi);
        static double round8(double value);
};
