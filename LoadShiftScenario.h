#pragma once

#include "TimeWindow.h"
#include "UsageDataSet.h"

class LoadShiftScenario {
private:
    double dailyShiftkWh;
    TimeWindow peakWindow;
    TimeWindow offPeakWindow;

public:
    LoadShiftScenario(double kWh, TimeWindow peak, TimeWindow offPeak);

    double getDailyShiftKWh() const;
    void setDailyShiftKWh(double kWh);
    TimeWindow getPeakWindow() const;
    TimeWindow getOffPeakWindow() const;
    void setWindows(TimeWindow peak, TimeWindow offPeak);
    UsageDataSet apply(const UsageDataSet& usage) const;
};
