#pragma once

#include <string>

// one OHLC bucket row
class OHLCEntry
{
public:
    // start a new bucket
    OHLCEntry(long long startEpoch, double firstPrice);

    // fold price into bucket
    void addPrice(double price);
    // bucket start time label
    std::string getLabel() const;

    // epoch seconds
    long long bucketStart = 0;
    double open = 0;
    double high = 0;
    double low = 0;
    double close = 0;
};
