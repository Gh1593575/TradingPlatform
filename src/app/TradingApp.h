#pragma once

#include "market/OrderBook.h"
#include "trading/TradingLog.h"
#include "trading/Wallet.h"
#include "users/UserManager.h"
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// interactive console trading app
class TradingApp
{
public:
    // loads market and saved trades
    TradingApp();
    // main menu loop
    void run();

private:
    // read-only market dataset
    static const std::string MARKET_FILE;

    OrderBook orderBook;
    UserManager userManager;
    TradingLog tradingLog;
    // set only while logged in
    std::unique_ptr<Wallet> wallet;
    User currentUser;
    bool loggedIn = false;

    // pre-login menu
    bool guestMenu();
    // post-login menu
    void userMenu();

    // register new account
    void registerUser();
    // log in existing user
    void login();
    // reset forgotten password
    void resetPassword();
    // end session
    void logout();

    // OHLC summary view
    void showOHLC();

    // place ask or bid
    void placeOrder(OrderBookType type);
    // show USDT balance
    void showBalance();
    // deposit funds
    void depositMoney();
    // withdraw funds
    void withdrawMoney();
    // last 5 trades
    void showRecentTrades();
    // totals per product
    void showActivityStats();
    // last 10 wallet entries
    void showWalletHistory();

    // run 5-day simulation
    void runSimulation();

    // ask for valid product
    std::string promptProduct();
    // optional date/time input
    std::optional<long long> promptDateTime(const std::string& prompt, bool isEndOfRange);
    // from/to date filter
    void promptDateRange(std::optional<long long>& from, std::optional<long long>& to);
    // prompt until validator accepts
    bool promptValidatedText(const std::string& prompt,
                             const std::function<bool(const std::string&, std::string&)>& validator,
                             std::string& out);
    // enter and confirm password
    bool promptNewPassword(std::string& password);

    // merge trades into order book
    void syncTradesToOrderBook(const std::vector<TradeRecord>& trades);
    // list available products
    void printProducts() const;
    // print formatted trade table
    static void printTradeTable(const std::vector<TradeRecord>& trades);
};
