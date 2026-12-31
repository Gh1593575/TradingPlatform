#pragma once

#include <string>
#include <vector>

// one wallet log entry
struct WalletLogEntry
{
    std::string timestamp;
    std::string username;
    std::string type;
    double amount = 0;
    double balanceAfter = 0;
    std::string note;
};

// single USDT balance wallet
class Wallet
{
public:
    // welcome bonus in USDT
    static constexpr double SIGNUP_BONUS = 10000.0;

    // load user's balance from CSV
    explicit Wallet(const std::string& walletUsername,
                    const std::string& walletFilePath = "data/users/USERS_WALLET.CSV",
                    const std::string& logFilePath = "data/users/USERS_WALLET_LOG.CSV");

    // current USDT balance
    double getBalance() const
    {
        return balance;
    }

    // grant sign-up bonus
    void grantSignUpBonus();
    // deposit positive USDT amount
    bool deposit(double amount);
    // withdraw available USDT
    bool withdraw(double amount);
    // apply trade cash effect
    bool applyTrade(double signedValue, const std::string& type, const std::string& note);
    // true if wallet can pay
    bool canAfford(double amount) const;
    // most recent n entries
    std::vector<WalletLogEntry> getRecentHistory(size_t n) const;

private:
    std::string username;
    std::string walletFile;
    std::string logFile;
    double balance = 0;

    static const std::string WALLET_HEADER;
    static const std::string LOG_HEADER;

    // update, save, and log balance
    bool changeBalance(double delta, const std::string& type, const std::string& note);
    // update user's balance row
    void saveBalance() const;
    // log one wallet movement
    void appendLog(const std::string& type, double delta, const std::string& note) const;
};
