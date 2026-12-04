#pragma once

#include "TimeWindow.h"

class TimeBand {
private:
    TimeWindow timeWindow;
    double bandRatePence;

public:
    TimeBand(TimeWindow window, double ratePence);
    TimeWindow getWindow() const;
    double getRate() const;
    void setRate(double pence);
};
