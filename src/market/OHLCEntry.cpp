#include "market/OHLCEntry.h"
#include "io/DateTimeUtils.h"

OHLCEntry::OHLCEntry(long long _bucketStart, double firstPrice)
: bucketStart(_bucketStart),
  open(firstPrice),
  high(firstPrice),
  low(firstPrice),
  close(firstPrice)
{
}

void OHLCEntry::addPrice(double price)
{
    if (price > high) high = price;
    if (price < low) low = price;
    close = price; // entries arrive in time order, so the latest price is the close
}

std::string OHLCEntry::getLabel() const
{
    return DateTimeUtils::formatMinute(bucketStart);
}
