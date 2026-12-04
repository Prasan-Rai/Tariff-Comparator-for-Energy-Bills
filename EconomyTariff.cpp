#include "EconomyTariff.h"
#include "Exceptions.h"
#include <vector>

// Turns the E7 rates and night window into time-of-use bands: the night band,
// plus a day band before and/or after it (D7: the night window can't cross midnight)
static std::vector<TimeBand> buildBands(double dayRatePence, double nightRatePence,
                                        const TimeWindow& nightWindow)
{
    if (nightWindow.lengthMinute() != 420) {
        throw TariffError("Economy 7 night window must be exactly 7 hours");
    }
    std::vector<TimeBand> bands;
    if (nightWindow.getStart() > 0) {
        bands.push_back(TimeBand(TimeWindow(0, nightWindow.getStart()), dayRatePence));
    }
    bands.push_back(TimeBand(nightWindow, nightRatePence));
    if (nightWindow.getEnd() < 1440) {
        bands.push_back(TimeBand(TimeWindow(nightWindow.getEnd(), 1440), dayRatePence));
    }
    return bands;
}

EconomyTariff::EconomyTariff(double dayRatePence, double nightRatePence,
                             double standingChargePence, TimeWindow nightWindow)
    : TimeUseTariff("Economy 7", standingChargePence,
                    buildBands(dayRatePence, nightRatePence, nightWindow)),
      dayRatePence(dayRatePence),
      nightRatePence(nightRatePence),
      nightWindow(nightWindow) {}

double EconomyTariff::getDayRate() const {
    return dayRatePence;
}

// Each setter rebuilds and re-validates the bands first, so rejected values leaves the tariff unchanged
void EconomyTariff::setDayRate(double pence) {
    setBands(buildBands(pence, nightRatePence, nightWindow));
    dayRatePence = pence;
}

double EconomyTariff::getNightRate() const {
    return nightRatePence;
}

void EconomyTariff::setNightRate(double pence) {
    setBands(buildBands(dayRatePence, pence, nightWindow));
    nightRatePence = pence;
}

TimeWindow EconomyTariff::getNightWindow() const {
    return nightWindow;
}

void EconomyTariff::setNightWindow(TimeWindow window) {
    setBands(buildBands(dayRatePence, nightRatePence, window));
    nightWindow = window;
}