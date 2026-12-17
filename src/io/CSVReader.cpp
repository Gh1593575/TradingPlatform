#include "io/CSVReader.h"
#include <iostream>
#include <fstream>
#include <stdexcept>

std::vector<OrderBookEntry> CSVReader::readCSV(const std::string& csvFilename)
{
    std::vector<OrderBookEntry> entries;
    std::ifstream csvFile{csvFilename};
    std::string line;
    size_t badLines = 0;

    if (!csvFile.is_open())
    {
        std::cout << "CSVReader::readCSV could not open " << csvFilename << std::endl;
        return entries;
    }

    entries.reserve(1100000); // the supplied dataset has ~1 million rows
    while (std::getline(csvFile, line))
    {
        if (line.empty()) continue;
        try
        {
            entries.push_back(stringsToOBE(tokenise(line, ',')));
        }
        catch (const std::exception&)
        {
            ++badLines; // corrupt line (e.g. "0.021873a78") - skip it, keep loading
        }
    }

    std::cout << "CSVReader::readCSV read " << entries.size() << " entries from "
              << csvFilename << " (" << badLines << " bad lines skipped)" << std::endl;
    return entries;
}

std::vector<std::vector<std::string>> CSVReader::readRows(const std::string& csvFile, bool skipHeader)
{
    std::vector<std::vector<std::string>> rows;
    std::ifstream file{csvFile};
    if (!file.is_open()) return rows;

    std::string line;
    bool first = true;
    while (std::getline(file, line))
    {
        if (first) { first = false; if (skipHeader) continue; }
        if (line.empty() || line == "\r") continue;
        rows.push_back(tokenise(line, ','));
    }
    return rows;
}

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
    // handle Windows line endings
    if (!tokens.empty() && !tokens.back().empty() && tokens.back().back() == '\r')
    {
        tokens.back().pop_back();
    }
    return tokens;
}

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
    // tokens: timestamp, product, type, price, amount
    return stringsToOBE(tokens[3], tokens[4], tokens[0], tokens[1], type);
}

OrderBookEntry CSVReader::stringsToOBE(const std::string& priceString,
                                       const std::string& amountString,
                                       const std::string& timestamp,
                                       const std::string& product,
                                       OrderBookType orderType,
                                       const std::string& username)
{
    size_t p1 = 0, p2 = 0;
    double price = std::stod(priceString, &p1);
    double amount = std::stod(amountString, &p2);
    // reject values such as "0.021873a78" where only part of the text is a number
    if (p1 != priceString.size() || p2 != amountString.size())
    {
        throw std::invalid_argument("bad number");
    }
    return OrderBookEntry{price, amount, timestamp, product, orderType, username};
}
