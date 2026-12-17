#include "app/TradingApp.h"
#include "app/InputHelper.h"
#include "io/DateTimeUtils.h"
#include "market/OHLCTable.h"
#include "io/CSVWriter.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <stdexcept>
#include <algorithm>

const std::string TradingApp::MARKET_FILE = "data/20200601.csv";

TradingApp::TradingApp() : orderBook(MARKET_FILE)
{
    if (orderBook.size() == 0)
    {
        throw std::runtime_error("No market data loaded. Make sure " + MARKET_FILE +
                                 " is in the working directory.");
    }
    // add earlier user/simulated trades so they appear in OHLC summaries
    std::vector<OrderBookEntry> saved;
    for (const TradeRecord& r : tradingLog.loadAll())
    {
        saved.push_back(TradingLog::toOrderBookEntry(r));
    }
    orderBook.addEntries(saved);
}

// =====================================================================
// Main loop
// =====================================================================

void TradingApp::run()
{
    std::cout << "\n=== Currency Exchange Technical Analysis Toolkit ===\n"
              << "Market data: " << orderBook.getFirstMarketTimestamp().substr(0, 19)
              << "  to  " << orderBook.getLastMarketTimestamp().substr(0, 19) << "\n";

    bool running = true;
    while (running)
    {
        try
        {
            if (loggedIn) userMenu();
            else running = guestMenu();
        }
        catch (const InputStreamClosed&)
        {
            throw; // input is gone: let main() exit cleanly
        }
        catch (const std::exception& e)
        {
            // any unexpected problem (e.g. a file that cannot be written) returns to the menu
            std::cout << "Something went wrong: " << e.what() << "\nReturning to the menu.\n";
        }
    }
    std::cout << "Goodbye!" << std::endl;
}

bool TradingApp::guestMenu()
{
    std::cout << "\n------ MAIN MENU ------\n"
              << "1: Register a new account\n"
              << "2: Log in\n"
              << "3: Reset a forgotten password\n"
              << "4: Exit\n";
    int choice = InputHelper::readIntInRange("Choose 1-4: ", 1, 4);
    switch (choice)
    {
        case 1: registerUser(); break;
        case 2: login(); break;
        case 3: resetPassword(); break;
        case 4: return false;
    }
    return true;
}

void TradingApp::userMenu()
{
    std::cout << "\n------ TRADING MENU ------  user " << currentUser.username
              << "  balance " << std::fixed << std::setprecision(2) << wallet->getBalance()
              << " USDT" << std::defaultfloat << "\n"
              << " 1: OHLC summary (asks / bids)\n"
              << " 2: Place an ask (sell)\n"
              << " 3: Place a bid (buy)\n"
              << " 4: Show wallet balance\n"
              << " 5: Deposit money\n"
              << " 6: Withdraw money\n"
              << " 7: Recent trades (last 5)\n"
              << " 8: Activity statistics\n"
              << " 9: Wallet history (last 10)\n"
              << "10: Run trading simulation\n"
              << "11: Log out\n";
    int choice = InputHelper::readIntInRange("Choose 1-11: ", 1, 11);
    switch (choice)
    {
        case 1: showOHLC(); break;
        case 2: placeOrder(OrderBookType::ask); break;
        case 3: placeOrder(OrderBookType::bid); break;
        case 4: showBalance(); break;
        case 5: depositMoney(); break;
        case 6: withdrawMoney(); break;
        case 7: showRecentTrades(); break;
        case 8: showActivityStats(); break;
        case 9: showWalletHistory(); break;
        case 10: runSimulation(); break;
        case 11: logout(); break;
    }
}

// =====================================================================
// Input helpers
// =====================================================================

void TradingApp::printProducts() const
{
    std::cout << "Available products:";
    for (const std::string& p : orderBook.getKnownProducts()) std::cout << "  " << p;
    std::cout << "\n";
}

std::string TradingApp::promptProduct()
{
    printProducts();
    while (true)
    {
        std::string product = InputHelper::toUpper(InputHelper::readNonEmpty("Enter product (e.g. ETH/USDT): "));
        if (orderBook.isKnownProduct(product)) return product;
        std::cout << "Unknown product '" << product << "'. Choose one from the list above." << std::endl;
    }
}

// Blank input = no filter. A date without a time covers the whole day when it is the END of a range.
std::optional<long long> TradingApp::promptDateTime(const std::string& prompt, bool isEndOfRange)
{
    while (true)
    {
        std::string line = InputHelper::readLine(prompt);
        if (line.empty()) return std::nullopt;
        long long epoch;
        bool hasTime = false;
        if (DateTimeUtils::parse(line, epoch, &hasTime))
        {
            if (isEndOfRange && !hasTime) epoch += DateTimeUtils::SECONDS_PER_DAY - 1;
            return epoch;
        }
        std::cout << "Invalid date. Use YYYY-MM-DD or YYYY-MM-DD HH:MM (or press Enter to skip)." << std::endl;
    }
}

void TradingApp::promptDateRange(std::optional<long long>& from, std::optional<long long>& to)
{
    while (true)
    {
        from = promptDateTime("From date/time (YYYY-MM-DD [HH:MM], Enter = no limit): ", false);
        to = promptDateTime("To date/time   (YYYY-MM-DD [HH:MM], Enter = no limit): ", true);
        if (from.has_value() && to.has_value() && *from > *to)
        {
            std::cout << "The start must not be after the end. Please enter the range again." << std::endl;
            continue;
        }
        return;
    }
}

// Asks for text until the validator accepts it. Typing 'cancel' aborts (returns false).
bool TradingApp::promptValidatedText(const std::string& prompt,
                                     bool (*validator)(const std::string&, std::string&),
                                     std::string& out)
{
    while (true)
    {
        std::string text = InputHelper::readNonEmpty(prompt);
        if (InputHelper::toUpper(text) == "CANCEL") return false;
        std::string error;
        if (validator(text, error))
        {
            out = text;
            return true;
        }
        std::cout << error << std::endl;
    }
}

// Asks for a new password twice. Blank input cancels (returns false).
bool TradingApp::promptNewPassword(std::string& password)
{
    while (true)
    {
        std::string first = InputHelper::readLine("Password (min 6 chars, blank to cancel): ", false);
        if (first.empty()) return false;
        std::string error;
        if (!UserManager::validatePassword(first, error))
        {
            std::cout << error << std::endl;
            continue;
        }
        std::string second = InputHelper::readLine("Re-enter the password: ", false);
        if (first != second)
        {
            std::cout << "The passwords do not match. Try again." << std::endl;
            continue;
        }
        password = first;
        return true;
    }
}

// =====================================================================
// TASK 2: register / login / reset
// =====================================================================

void TradingApp::registerUser()
{
    std::cout << "\n--- Register (type 'cancel' at a prompt to go back) ---\n";
    std::string fullName, email, password;

    if (!promptValidatedText("Full name: ", UserManager::validateName, fullName)) return;
    if (!promptValidatedText("E-mail address: ", UserManager::validateEmail, email)) return;

    // avoid duplicates / re-registration
    if (userManager.emailExists(email))
    {
        std::cout << "An account with this e-mail address already exists. "
                  << "Please log in (or reset your password)." << std::endl;
        return;
    }
    if (!promptNewPassword(password)) return;

    User user = userManager.registerUser(fullName, email, password);

    Wallet newWallet(user.username);
    newWallet.grantSignUpBonus();

    std::cout << "\nRegistration successful!\n"
              << "  Your username is: " << user.username << "   <-- write this down, you need it to log in\n"
              << "  Sign-up bonus of " << Wallet::SIGNUP_BONUS << " USDT added to your wallet.\n";
}

void TradingApp::login()
{
    std::cout << "\n--- Log in ---\n";
    const int MAX_ATTEMPTS = 3;
    for (int attempt = 1; attempt <= MAX_ATTEMPTS; ++attempt)
    {
        std::string username = InputHelper::readLine("Username (10 digits, blank to cancel): ");
        if (username.empty()) return;
        std::string password = InputHelper::readLine("Password: ", false);

        User user;
        if (userManager.authenticate(username, password, user))
        {
            currentUser = user;
            wallet = std::make_unique<Wallet>(user.username);
            loggedIn = true;
            std::cout << "Welcome back, " << user.fullName << "!" << std::endl;
            return;
        }
        std::cout << "Invalid username or password (" << attempt << "/" << MAX_ATTEMPTS << ")." << std::endl;
    }
    std::cout << "Too many failed attempts. Returning to the main menu." << std::endl;
}

void TradingApp::resetPassword()
{
    std::cout << "\n--- Reset password ---\n"
              << "To prove it is you, enter the details you registered with.\n";
    std::string username = InputHelper::readLine("Username (blank to cancel): ");
    if (username.empty()) return;
    std::string email = InputHelper::readNonEmpty("E-mail address: ");
    std::string fullName = InputHelper::readNonEmpty("Full name: ");

    std::string newPassword;
    std::cout << "Now choose a new password.\n";
    if (!promptNewPassword(newPassword)) return;

    // The same message is shown whichever detail was wrong, so nothing is revealed to a stranger.
    if (userManager.resetPassword(username, email, fullName, newPassword))
        std::cout << "Password updated. You can now log in with the new password." << std::endl;
    else
        std::cout << "The details do not match our records. Password not changed." << std::endl;
}

void TradingApp::logout()
{
    std::cout << "Logged out. Goodbye, " << currentUser.fullName << "." << std::endl;
    wallet.reset();
    currentUser = User{};
    loggedIn = false;
}

// =====================================================================
// TASK 1: OHLC summary
// =====================================================================

void TradingApp::showOHLC()
{
    std::cout << "\n--- OHLC summary ---\n";
    std::string product = promptProduct();

    std::cout << "1: asks   2: bids\n";
    int side = InputHelper::readIntInRange("Which orders? (1-2): ", 1, 2);
    OrderBookType type = (side == 1) ? OrderBookType::ask : OrderBookType::bid;

    std::cout << "Duration: 1: 5mins  2: 10mins  3: 60mins  4: 4hrs  5: daily\n";
    int d = InputHelper::readIntInRange("Choose 1-5 (Enter = 5mins): ", 1, 5, 1);
    const long long intervals[] = {OHLCTable::FIVE_MINS, OHLCTable::TEN_MINS, OHLCTable::SIXTY_MINS,
                                   OHLCTable::FOUR_HOURS, OHLCTable::DAILY};
    const char* names[] = {"5mins", "10mins", "60mins", "4hrs", "daily"};

    std::cout << "Optional date range filter (press Enter to use all data).\n";
    std::optional<long long> from, to;
    promptDateRange(from, to);

    std::vector<OrderBookEntry> entries = orderBook.getOrders(type, product, from, to);
    OHLCTable table = OHLCTable::build(entries, intervals[d - 1]);

    if (table.empty())
    {
        std::cout << "No " << OrderBookEntry::orderBookTypeToString(type) << "s found for "
                  << product << " in that period." << std::endl;
        return;
    }
    std::cout << "\n" << names[d - 1] << " OHLC for " << OrderBookEntry::orderBookTypeToString(type)
              << "s on " << product << "  (" << entries.size() << " orders, "
              << table.size() << " rows)\n";
    table.print(std::cout);
}

// =====================================================================
// TASK 3: wallet and trades
// =====================================================================

void TradingApp::printTradeTable(const std::vector<TradeRecord>& trades)
{
    std::cout << std::left << std::setw(27) << "Timestamp" << std::setw(10) << "Product"
              << std::setw(5) << "Type" << std::right << std::setw(16) << "Price"
              << std::setw(18) << "Amount" << std::setw(12) << "USDT value"
              << std::setw(6) << " Src" << "\n"
              << std::string(94, '-') << "\n";
    for (const TradeRecord& t : trades)
    {
        std::cout << std::left << std::setw(27) << t.timestamp << std::setw(10) << t.product
                  << std::setw(5) << OrderBookEntry::orderBookTypeToString(t.type)
                  << std::right << std::fixed
                  << std::setw(16) << std::setprecision(8) << t.price
                  << std::setw(18) << std::setprecision(8) << t.amount
                  << std::setw(12) << std::setprecision(2) << t.valueUsdt
                  << std::setw(6) << (t.source == "SIM" ? " SIM" : " USER") << "\n";
    }
    std::cout << std::defaultfloat;
}

void TradingApp::placeOrder(OrderBookType type)
{
    const bool isBid = (type == OrderBookType::bid);
    std::cout << "\n--- Place " << (isBid ? "a bid (buy)" : "an ask (sell)") << " ---\n";

    std::string product = promptProduct();
    double mean = orderBook.getMeanPrice(product);
    std::cout << "Market average price for " << product << ": " << std::fixed
              << std::setprecision(8) << mean << std::defaultfloat << "\n";

    double price = InputHelper::readPositiveDouble("Price: ");
    double amount = InputHelper::readPositiveDouble("Amount: ");

    // sanity check: warn about prices far from the market average (likely typing mistakes)
    if (mean > 0 && std::fabs(price - mean) / mean > 0.5)
    {
        if (!InputHelper::confirm("This price is more than 50% away from the market average. Continue"))
        {
            std::cout << "Order cancelled." << std::endl;
            return;
        }
    }

    double value = orderBook.getUsdtValue(product, price, amount);
    std::cout << "Order value: " << std::fixed << std::setprecision(2) << value << " USDT"
              << std::defaultfloat << "\n";

    if (isBid && !wallet->canAfford(value))
    {
        std::cout << "Insufficient funds: you have " << std::fixed << std::setprecision(2)
                  << wallet->getBalance() << " USDT but need " << value << " USDT."
                  << std::defaultfloat << std::endl;
        return;
    }
    if (!InputHelper::confirm("Confirm this order"))
    {
        std::cout << "Order cancelled." << std::endl;
        return;
    }

    if (!wallet->applyTrade(isBid ? -value : value, isBid ? "TRADE_BID" : "TRADE_ASK", "MANUAL " + product))
    {
        std::cout << "The wallet could not process this order." << std::endl;
        return;
    }
    TradeRecord record{DateTimeUtils::currentTimestamp(), product, type, price, amount,
                       currentUser.username, "MANUAL", value, wallet->getBalance()};
    tradingLog.append(record);
    orderBook.addEntries({TradingLog::toOrderBookEntry(record)});

    std::cout << "Order recorded. New balance: " << std::fixed << std::setprecision(2)
              << wallet->getBalance() << " USDT" << std::defaultfloat << std::endl;
}

void TradingApp::showBalance()
{
    std::cout << "\nWallet balance for " << currentUser.username << ": " << std::fixed
              << std::setprecision(2) << wallet->getBalance() << " USDT" << std::defaultfloat << std::endl;
}

void TradingApp::depositMoney()
{
    std::cout << "\n--- Deposit ---\n";
    double amount = InputHelper::readPositiveDouble("Amount to deposit (USDT): ");
    if (wallet->deposit(amount))
        std::cout << "Deposited. New balance: " << std::fixed << std::setprecision(2)
                  << wallet->getBalance() << " USDT" << std::defaultfloat << std::endl;
    else
        std::cout << "Deposit failed." << std::endl;
}

void TradingApp::withdrawMoney()
{
    std::cout << "\n--- Withdraw ---\n";
    double amount = InputHelper::readPositiveDouble("Amount to withdraw (USDT): ");
    if (wallet->withdraw(amount))
        std::cout << "Withdrawn. New balance: " << std::fixed << std::setprecision(2)
                  << wallet->getBalance() << " USDT" << std::defaultfloat << std::endl;
    else
        std::cout << "Insufficient funds: your balance is " << std::fixed << std::setprecision(2)
                  << wallet->getBalance() << " USDT." << std::defaultfloat << std::endl;
}

void TradingApp::showRecentTrades()
{
    std::vector<TradeRecord> mine = tradingLog.loadForUser(currentUser.username);
    if (mine.empty())
    {
        std::cout << "\nYou have no trades yet." << std::endl;
        return;
    }
    // the log is in the order trades were executed, so the last five lines are the most recent
    size_t count = std::min<size_t>(5, mine.size());
    std::vector<TradeRecord> recent(mine.end() - static_cast<long>(count), mine.end());
    std::reverse(recent.begin(), recent.end()); // newest first
    std::cout << "\nYour last " << count << " transactions (newest first):\n";
    printTradeTable(recent);
}

void TradingApp::showActivityStats()
{
    std::cout << "\n--- Activity statistics ---\n"
              << "1: all products\n2: one product\n";
    int choice = InputHelper::readIntInRange("Choose 1-2: ", 1, 2);
    std::string product;
    if (choice == 2) product = promptProduct();

    std::cout << "Optional timeframe for the trades (press Enter for all time).\n";
    std::optional<long long> from, to;
    promptDateRange(from, to);

    auto stats = TradingLog::summarise(tradingLog.loadForUser(currentUser.username), product, from, to);
    if (stats.empty())
    {
        std::cout << "No trades found for those filters." << std::endl;
        return;
    }

    ActivityStats total;
    std::cout << "\n" << std::left << std::setw(12) << "Product" << std::right << std::setw(8) << "Asks"
              << std::setw(8) << "Bids" << std::setw(18) << "Spent (USDT)" << std::setw(18) << "Earned (USDT)" << "\n"
              << std::string(64, '-') << "\n" << std::fixed << std::setprecision(2);
    for (const auto& entry : stats)
    {
        const ActivityStats& s = entry.second;
        std::cout << std::left << std::setw(12) << entry.first << std::right << std::setw(8) << s.asks
                  << std::setw(8) << s.bids << std::setw(18) << s.spent << std::setw(18) << s.earned << "\n";
        total.asks += s.asks; total.bids += s.bids; total.spent += s.spent; total.earned += s.earned;
    }
    std::cout << std::string(64, '-') << "\n" << std::left << std::setw(12) << "TOTAL" << std::right
              << std::setw(8) << total.asks << std::setw(8) << total.bids
              << std::setw(18) << total.spent << std::setw(18) << total.earned << "\n" << std::defaultfloat;
}

void TradingApp::showWalletHistory()
{
    auto history = wallet->getRecentHistory(10);
    if (history.empty())
    {
        std::cout << "\nNo wallet activity yet." << std::endl;
        return;
    }
    std::cout << "\nLast " << history.size() << " wallet movements:\n"
              << std::left << std::setw(27) << "Timestamp" << std::setw(14) << "Type"
              << std::right << std::setw(14) << "Amount" << std::setw(16) << "Balance after"
              << "  Note\n" << std::string(82, '-') << "\n" << std::fixed << std::setprecision(2);
    for (const WalletLogEntry& e : history)
    {
        std::cout << std::left << std::setw(27) << e.timestamp << std::setw(14) << e.type
                  << std::right << std::setw(14) << e.amount << std::setw(16) << e.balanceAfter
                  << "  " << e.note << "\n";
    }
    std::cout << std::defaultfloat;
}

// =====================================================================
// TASK 4: simulation
// =====================================================================

void TradingApp::runSimulation()
{
    std::cout << "\n--- Trading simulation ---\n";
    Simulator simulator(orderBook, tradingLog);
    std::vector<TradeRecord> plan = simulator.generatePlan(currentUser.username);
    if (plan.empty())
    {
        std::cout << "Could not generate any trades." << std::endl;
        return;
    }
    std::cout << "Prepared " << plan.size() << " trades (5 asks + 5 bids per product) from "
              << plan.front().timestamp.substr(0, 10) << " to " << plan.back().timestamp.substr(0, 10) << ".\n";

    double shortfall = Simulator::calculateShortfall(plan, wallet->getBalance());
    if (shortfall > 0)
    {
        std::cout << std::fixed << std::setprecision(2)
                  << "Warning: your balance (" << wallet->getBalance() << " USDT) is not enough for every trade."
                  << " About " << shortfall << " USDT more is needed.\n" << std::defaultfloat
                  << "1: Deposit the missing amount now and run all trades\n"
                  << "2: Run anyway (bids you cannot afford will be skipped)\n"
                  << "3: Cancel\n";
        int choice = InputHelper::readIntInRange("Choose 1-3: ", 1, 3);
        if (choice == 3) { std::cout << "Simulation cancelled." << std::endl; return; }
        if (choice == 1) wallet->deposit(shortfall);
    }
    else if (!InputHelper::confirm("Your balance covers every trade. Run the simulation"))
    {
        std::cout << "Simulation cancelled." << std::endl;
        return;
    }

    SimulationResult result = simulator.execute(plan, *wallet);

    // make the new trades visible to the OHLC summaries
    std::vector<OrderBookEntry> newEntries;
    for (const TradeRecord& t : result.executed) newEntries.push_back(TradingLog::toOrderBookEntry(t));
    orderBook.addEntries(newEntries);

    std::cout << "\nExecuted trades:\n";
    printTradeTable(result.executed);
    std::cout << "\nExecuted: " << result.executed.size() << "   Skipped (insufficient funds): "
              << result.skipped.size() << "\nNew balance: " << std::fixed << std::setprecision(2)
              << wallet->getBalance() << " USDT" << std::defaultfloat << std::endl;
    if (!result.skipped.empty())
    {
        std::cout << "Skipped trades:\n";
        printTradeTable(result.skipped);
    }
}
