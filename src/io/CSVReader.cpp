#include "io/CSVReader.h"
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace
{
constexpr size_t EXPECTED_MARKET_ROWS = 1100000;
}

// load market order book CSV
std::vector<OrderBookEntry> CSVReader::readCSV(const std::string& csvFilename)
{
    std::vector<OrderBookEntry> entries;
    std::ifstream csvFile{csvFilename};
    std::string line;
    size_t badLines = 0;

    // bail if file missing
    if (!csvFile.is_open())
    {
        std::cout << "CSVReader::readCSV could not open " << csvFilename << std::endl;
        return entries;
    }

    // preallocate for ~1M rows
    entries.reserve(EXPECTED_MARKET_ROWS);
    while (std::getline(csvFile, line))
    {
        if (line.empty())
        {
            continue;
        }
        try
        {
            entries.push_back(stringsToOBE(tokenise(line, ',')));
        }
        catch (const std::exception&)
        {
            // skip corrupt lines
            ++badLines;
        }
    }

    std::cout << "CSVReader::readCSV read " << entries.size() << " entries from "
              << csvFilename << " (" << badLines << " bad lines skipped)" << std::endl;
    return entries;
}

// read CSV into row vectors
std::vector<std::vector<std::string>> CSVReader::readRows(const std::string& csvFile,
                                                          bool skipHeader)
{
    std::vector<std::vector<std::string>> rows;
    std::ifstream file{csvFile};
    if (!file.is_open())
    {
        return rows;
    }

    std::string line;
    bool first = true;
    while (std::getline(file, line))
    {
        // skip header when requested
        if (first)
        {
            first = false;
            if (skipHeader)
            {
                continue;
            }
        }
        // ignore blank lines
        if (line.empty() || line == "\r")
        {
            continue;
        }
        rows.push_back(tokenise(line, ','));
    }
    return rows;
}

// split line keeping empty fields
std::vector<std::string> CSVReader::tokenise(const std::string& csvLine, char separator)
{
    std::vector<std::string> tokens;
    size_t start = 0;
    while (true)
    {
        size_t end = csvLine.find(separator, start);
        if (end == std::string::npos)
        {
            tokens.push_back(csvLine.substr(start));
            break;
        }
        tokens.push_back(csvLine.substr(start, end - start));
        start = end + 1;
    }
    // handle Windows CRLF endings
    if (!tokens.empty() && !tokens.back().empty() && tokens.back().back() == '\r')
    {
        tokens.back().pop_back();
    }
    return tokens;
}

// expect 5 market CSV columns
OrderBookEntry CSVReader::stringsToOBE(const std::vector<std::string>& tokens)
{
    if (tokens.size() != 5)
    {
        throw std::invalid_argument("expected 5 fields");
    }
    OrderBookType type = OrderBookEntry::stringToOrderBookType(tokens[2]);
    if (type == OrderBookType::unknown)
    {
        throw std::invalid_argument("unknown order type");
    }
    // timestamp, product, type, price, amount
    return stringsToOBE(tokens[3], tokens[4], tokens[0], tokens[1], type);
}

// parse strings into OrderBookEntry
OrderBookEntry CSVReader::stringsToOBE(const std::string& priceString,
                                       const std::string& amountString,
                                       const std::string& timestamp,
                                       const std::string& product,
                                       OrderBookType orderType,
                                       const std::string& username)
{
    size_t p1 = 0;
    size_t p2 = 0;
    double price = std::stod(priceString, &p1);
    double amount = std::stod(amountString, &p2);
    // reject partial numbers like 0.1a2
    if (p1 != priceString.size() || p2 != amountString.size())
    {
        throw std::invalid_argument("bad number");
    }
    return OrderBookEntry{price, amount, timestamp, product, orderType, username};
}
