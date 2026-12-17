#pragma once

#include <string>
#include <vector>

/** One line of the wallet history (USERS_WALLET_LOG.CSV). */
struct WalletLogEntry
{
    std::string timestamp;
    std::string username;
    std::string type;       // SIGNUP_BONUS, DEPOSIT, WITHDRAWAL, TRADE_BID, TRADE_ASK
    double amount;          // signed change in the balance
    double balanceAfter;
    std::string note;
};

/**
 * TASK 3: a user's wallet. The wallet holds ONE balance, expressed in USDT.
 *   USERS_WALLET.CSV      username,balance          (latest balance, one row per user)
 *   USERS_WALLET_LOG.CSV  every deposit / withdrawal / trade that changed the balance
 * Every change is saved immediately so no data is lost if the program stops.
 */
class Wallet
{
    public:
        static constexpr double SIGNUP_BONUS = 10000.0;

        /** Loads the balance of the user (a 0 balance row is created if none exists) */
        explicit Wallet(const std::string& username,
                        const std::string& walletFile = "data/users/USERS_WALLET.CSV",
                        const std::string& logFile = "data/users/USERS_WALLET_LOG.CSV");

        double getBalance() const { return balance; }
        const std::string& getUsername() const { return username; }

        /** Gives the new-user bonus (called once, at registration) */
        void grantSignUpBonus();

        /** Adds money. Returns false for an invalid amount. */
        bool deposit(double amount);

        /** Takes money away. Returns false if the amount is invalid or funds are insufficient. */
        bool withdraw(double amount);

        /** Applies the cash effect of a trade (negative for a bid, positive for an ask).
         *  Returns false (and changes nothing) if a bid cannot be afforded. */
        bool applyTrade(double signedValue, const std::string& type, const std::string& note);

        /** True if the wallet could pay for this amount */
        bool canAfford(double amount) const;

        /** The most recent n wallet log lines for this user (newest last) */
        std::vector<WalletLogEntry> getRecentHistory(size_t n) const;

    private:
        std::string username;
        std::string walletFile;
        std::string logFile;
        double balance = 0;

        static const std::string WALLET_HEADER;
        static const std::string LOG_HEADER;

        bool changeBalance(double delta, const std::string& type, const std::string& note);
        void saveBalance() const;
        void appendLog(const std::string& type, double delta, const std::string& note) const;
};
