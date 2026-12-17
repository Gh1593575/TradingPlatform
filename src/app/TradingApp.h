#pragma once

#include "market/OrderBook.h"
#include "users/UserManager.h"
#include "trading/TradingLog.h"
#include "trading/Wallet.h"
#include "trading/Simulator.h"
#include <memory>
#include <string>
#include <optional>
#include <vector>

/**
 * TASK 5: the interactive console application (menus + input handling).
 * Before login only register / login / reset are offered; trading features
 * become available once a user has logged in with valid credentials.
 */
class TradingApp
{
    public:
        /** Loads the market data and the saved trading history */
        TradingApp();

        /** Runs the menu loop until the user exits */
        void run();

    private:
        static const std::string MARKET_FILE;

        OrderBook orderBook;
        UserManager userManager;
        TradingLog tradingLog;
        std::unique_ptr<Wallet> wallet;   // only exists while a user is logged in
        User currentUser;
        bool loggedIn = false;

        // menus
        bool guestMenu();                 // returns false when the user chooses to exit
        void userMenu();

        // TASK 2
        void registerUser();
        void login();
        void resetPassword();
        void logout();

        // TASK 1
        void showOHLC();

        // TASK 3
        void placeOrder(OrderBookType type);
        void showBalance();
        void depositMoney();
        void withdrawMoney();
        void showRecentTrades();
        void showActivityStats();
        void showWalletHistory();

        // TASK 4
        void runSimulation();

        // input helpers
        std::string promptProduct();
        std::optional<long long> promptDateTime(const std::string& prompt, bool isEndOfRange);
        void promptDateRange(std::optional<long long>& from, std::optional<long long>& to);
        bool promptValidatedText(const std::string& prompt,
                                 bool (*validator)(const std::string&, std::string&),
                                 std::string& out);
        bool promptNewPassword(std::string& password);

        // output helpers
        void printProducts() const;
        static void printTradeTable(const std::vector<TradeRecord>& trades);
};
