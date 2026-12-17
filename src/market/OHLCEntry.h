#pragma once

#include <string>

/** One row of the OHLC summary table: the Open/High/Low/Close prices seen in one time bucket. */
class OHLCEntry
{
    public:
        OHLCEntry(long long _bucketStart, double firstPrice);

        /** Updates High/Low/Close with another price that falls in the same bucket */
        void addPrice(double price);

        /** "YYYY-MM-DD HH:MM" label for the start of the bucket */
        std::string getLabel() const;

        long long bucketStart; // epoch seconds
        double open;
        double high;
        double low;
        double close;
};
