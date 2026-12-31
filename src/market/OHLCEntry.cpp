#include "market/OHLCEntry.h"
#include "io/DateTimeUtils.h"

// seed OHLC from first price
OHLCEntry::OHLCEntry(long long startEpoch, double firstPrice)
    : bucketStart(startEpoch),
      open(firstPrice),
      high(firstPrice),
      low(firstPrice),
      close(firstPrice)
{
}

// update high, low, close
void OHLCEntry::addPrice(double price)
{
    if (price > high)
    {
        high = price;
    }
    if (price < low)
    {
        low = price;
    }
    // newest price becomes close
    close = price;
}

// format bucket timestamp
std::string OHLCEntry::getLabel() const
{
    return DateTimeUtils::formatMinute(bucketStart);
}
