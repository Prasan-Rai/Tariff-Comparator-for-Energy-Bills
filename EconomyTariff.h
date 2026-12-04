#pragma once

#include "TimeUseTariff.h"
#include "TimeWindow.h"

// F8: an Economy 7 tariff is a time-of-use tariff with a 7-hour night band
// and a day rate for the rest of the day
class EconomyTariff : public TimeUseTariff {
private:
    double dayRatePence;
    double nightRatePence;
    TimeWindow nightWindow;

public:
    EconomyTariff(double dayRatePence, double nightRatePence,
                  double standingChargePence, TimeWindow nightWindow);

    double getDayRate() const;
    void setDayRate(double pence);
    double getNightRate() const;
    void setNightRate(double pence);
    TimeWindow getNightWindow() const;
    void setNightWindow(TimeWindow window);
};