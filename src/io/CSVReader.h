#pragma once

#include "market/OrderBookEntry.h"
#include <vector>
#include <string>

/** Reads CSV files (market data and the user data files). */
class CSVReader
{
    public:
        /** Reads a market-format CSV (timestamp,product,type,price,amount). Bad lines are skipped. */
        static std::vector<OrderBookEntry> readCSV(const std::string& csvFile);

        /** Reads any CSV into rows of tokens; optionally skips the first (header) line.
         *  Returns an empty vector if the file does not exist. */
        static std::vector<std::vector<std::string>> readRows(const std::string& csvFile,
                                                              bool skipHeader);

        /** Splits a line on the separator. Empty fields are preserved. */
        static std::vector<std::string> tokenise(const std::string& csvLine, char separator);

        /** Builds an OrderBookEntry from already-split strings; throws std::exception if invalid */
        static OrderBookEntry stringsToOBE(const std::string& price,
                                           const std::string& amount,
                                           const std::string& timestamp,
                                           const std::string& product,
                                           OrderBookType orderType,
                                           const std::string& username = "dataset");

    private:
        static OrderBookEntry stringsToOBE(const std::vector<std::string>& tokens);
};
