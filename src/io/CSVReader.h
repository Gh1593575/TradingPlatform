#pragma once

#include "market/OrderBookEntry.h"
#include <string>
#include <vector>

// reads CSV files
class CSVReader
{
public:
    // load market CSV rows
    static std::vector<OrderBookEntry> readCSV(const std::string& csvFilename);
    // read any CSV as tokens
    static std::vector<std::vector<std::string>> readRows(const std::string& csvFile,
                                                          bool skipHeader);
    // split line on delimiter
    static std::vector<std::string> tokenise(const std::string& csvLine, char separator);
    // build entry from strings
    static OrderBookEntry stringsToOBE(const std::string& priceString,
                                       const std::string& amountString,
                                       const std::string& timestamp,
                                       const std::string& product,
                                       OrderBookType orderType,
                                       const std::string& username = "dataset");

private:
    // build entry from row tokens
    static OrderBookEntry stringsToOBE(const std::vector<std::string>& tokens);
};
