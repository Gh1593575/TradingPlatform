#include "trading/Wallet.h"
#include "io/CSVReader.h"
#include "io/CSVWriter.h"
#include "io/DateTimeUtils.h"
#include <cmath>
#include <exception>

const std::string Wallet::WALLET_HEADER = "username,balance";
const std::string Wallet::LOG_HEADER = "timestamp,username,type,amount,balance_after,note";

Wallet::Wallet(const std::string& user, const std::string& wFile, const std::string& lFile)
: username(user), walletFile(wFile), logFile(lFile)
{
    bool found = false;
    for (const auto& row : CSVReader::readRows(walletFile, true))
    {
        if (row.size() == 2 && row[0] == username)
        {
            try { balance = std::stod(row[1]); found = true; }
            catch (const std::exception&) { balance = 0; }
            break;
        }
    }
    if (!found) saveBalance(); // first time this user has a wallet row
}

bool Wallet::canAfford(double amount) const
{
    return balance + 1e-9 >= amount; // tiny tolerance for floating point rounding
}

bool Wallet::changeBalance(double delta, const std::string& type, const std::string& note)
{
    if (!std::isfinite(delta)) return false;
    if (delta < 0 && !canAfford(-delta)) return false; // never allow a negative balance

    balance += delta;
    if (balance < 0 && balance > -1e-9) balance = 0; // clean up rounding dust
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
    if (!std::isfinite(amount) || amount <= 0) return false;
    return changeBalance(amount, "DEPOSIT", "Deposit");
}

bool Wallet::withdraw(double amount)
{
    if (!std::isfinite(amount) || amount <= 0) return false;
    return changeBalance(-amount, "WITHDRAWAL", "Withdrawal");
}

bool Wallet::applyTrade(double signedValue, const std::string& type, const std::string& note)
{
    return changeBalance(signedValue, type, note);
}

// Rewrites USERS_WALLET.CSV with this user's latest balance (other users' rows are kept).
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
    if (!updated) rows.push_back({username, CSVWriter::num(balance)});
    CSVWriter::writeAll(walletFile, WALLET_HEADER, rows);
}

void Wallet::appendLog(const std::string& type, double delta, const std::string& note) const
{
    CSVWriter::appendRow(logFile, LOG_HEADER,
        {DateTimeUtils::currentTimestamp(), username, type,
         CSVWriter::num(delta), CSVWriter::num(balance), note});
}

std::vector<WalletLogEntry> Wallet::getRecentHistory(size_t n) const
{
    std::vector<WalletLogEntry> mine;
    for (const auto& row : CSVReader::readRows(logFile, true))
    {
        if (row.size() != 6 || row[1] != username) continue;
        try
        {
            mine.push_back({row[0], row[1], row[2], std::stod(row[3]), std::stod(row[4]), row[5]});
        }
        catch (const std::exception&) { /* skip damaged row */ }
    }
    if (mine.size() > n) mine.erase(mine.begin(), mine.end() - static_cast<long>(n));
    return mine;
}
