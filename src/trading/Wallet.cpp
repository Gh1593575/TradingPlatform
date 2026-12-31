#include "trading/Wallet.h"
#include "io/CSVReader.h"
#include "io/CSVWriter.h"
#include "io/DateTimeUtils.h"
#include <cmath>
#include <exception>

namespace
{
constexpr double BALANCE_EPSILON = 1e-9;
}

const std::string Wallet::WALLET_HEADER = "username,balance";
const std::string Wallet::LOG_HEADER = "timestamp,username,type,amount,balance_after,note";

// load balance for this user
Wallet::Wallet(const std::string& walletUsername,
               const std::string& walletFilePath,
               const std::string& logFilePath)
    : username(walletUsername),
      walletFile(walletFilePath),
      logFile(logFilePath)
{
    bool found = false;
    for (const auto& row : CSVReader::readRows(walletFile, true))
    {
        if (row.size() == 2 && row[0] == username)
        {
            try
            {
                balance = std::stod(row[1]);
                found = true;
            }
            catch (const std::exception&)
            {
                balance = 0;
            }
            break;
        }
    }
    // create initial 0 row
    if (!found)
    {
        saveBalance();
    }
}

// allow tiny floating-point tolerance
bool Wallet::canAfford(double amount) const
{
    return balance + BALANCE_EPSILON >= amount;
}

// update balance and persist immediately
bool Wallet::changeBalance(double delta, const std::string& type, const std::string& note)
{
    if (!std::isfinite(delta))
    {
        return false;
    }
    if (delta < 0 && !canAfford(-delta))
    {
        return false;
    }

    balance += delta;
    // wipe tiny negative rounding dust
    if (balance < 0 && balance > -BALANCE_EPSILON)
    {
        balance = 0;
    }
    saveBalance();
    appendLog(type, delta, note);
    return true;
}

void Wallet::grantSignUpBonus()
{
    changeBalance(SIGNUP_BONUS, "SIGNUP_BONUS", "Welcome bonus");
}

bool Wallet::deposit(double amount)
{
    if (!std::isfinite(amount) || amount <= 0)
    {
        return false;
    }
    return changeBalance(amount, "DEPOSIT", "Deposit");
}

bool Wallet::withdraw(double amount)
{
    if (!std::isfinite(amount) || amount <= 0)
    {
        return false;
    }
    return changeBalance(-amount, "WITHDRAWAL", "Withdrawal");
}

bool Wallet::applyTrade(double signedValue, const std::string& type, const std::string& note)
{
    return changeBalance(signedValue, type, note);
}

// keep other users' rows intact
void Wallet::saveBalance() const
{
    auto rows = CSVReader::readRows(walletFile, true);
    bool updated = false;
    for (auto& row : rows)
    {
        if (row.size() == 2 && row[0] == username)
        {
            row[1] = CSVWriter::num(balance);
            updated = true;
        }
    }
    if (!updated)
    {
        rows.push_back({username, CSVWriter::num(balance)});
    }
    CSVWriter::writeAll(walletFile, WALLET_HEADER, rows);
}

// write movement to log CSV
void Wallet::appendLog(const std::string& type, double delta, const std::string& note) const
{
    CSVWriter::appendRow(logFile, LOG_HEADER,
                         {DateTimeUtils::currentTimestamp(), username, type,
                          CSVWriter::num(delta), CSVWriter::num(balance), note});
}

// last n wallet movements
std::vector<WalletLogEntry> Wallet::getRecentHistory(size_t n) const
{
    std::vector<WalletLogEntry> mine;
    for (const auto& row : CSVReader::readRows(logFile, true))
    {
        if (row.size() != 6 || row[1] != username)
        {
            continue;
        }
        try
        {
            mine.push_back({row[0], row[1], row[2], std::stod(row[3]), std::stod(row[4]), row[5]});
        }
        catch (const std::exception&)
        {
            // skip bad rows
        }
    }
    // keep only last n rows
    if (mine.size() > n)
    {
        mine.erase(mine.begin(), mine.end() - static_cast<long>(n));
    }
    return mine;
}
