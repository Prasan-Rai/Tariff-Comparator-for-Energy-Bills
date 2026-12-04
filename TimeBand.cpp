#include "TimeBand.h"
#include "Exceptions.h"

TimeBand::TimeBand(TimeWindow window, double ratePence)
    : timeWindow(window), bandRatePence(ratePence) {
    if (ratePence < 0) {
        throw TariffError("Band rate cannot be negative");
    }
}

TimeWindow TimeBand::getWindow() const {
    return timeWindow;
}

double TimeBand::getRate() const {
    return bandRatePence;
}

void TimeBand::setRate(double pence) {
    if (pence < 0) {
        throw TariffError("Band rate cannot be negative");
    }
    bandRatePence = pence;
}
