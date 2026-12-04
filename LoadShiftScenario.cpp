#include "LoadShiftScenario.h"
#include "DailyUsage.h"
#include "Exceptions.h"
#include <cmath>

// F17: X must be a real number of kWh, 0 or more
static void checkShift(double kWh) {
    if (!std::isfinite(kWh) || kWh < 0) {
        throw InputError("Daily shift must be a number of kWh, 0 or more");
    }
}

// F17: usage can't be moved from a window into itself
static void checkWindows(const TimeWindow& peak, const TimeWindow& offPeak) {
    if (peak.overlap(offPeak)) {
        throw InputError("Peak and off-peak windows must not overlap");
    }
}

LoadShiftScenario::LoadShiftScenario(double kWh, TimeWindow peak, TimeWindow offPeak)
    : dailyShiftkWh(kWh), peakWindow(peak), offPeakWindow(offPeak) {
    checkShift(kWh);
    checkWindows(peak, offPeak);
}

double LoadShiftScenario::getDailyShiftKWh() const {
    return dailyShiftkWh;
}

void LoadShiftScenario::setDailyShiftKWh(double kWh) {
    checkShift(kWh);
    dailyShiftkWh = kWh;
}

TimeWindow LoadShiftScenario::getPeakWindow() const {
    return peakWindow;
}

TimeWindow LoadShiftScenario::getOffPeakWindow() const {
    return offPeakWindow;
}

void LoadShiftScenario::setWindows(TimeWindow peak, TimeWindow offPeak) {
    checkWindows(peak, offPeak);
    peakWindow = peak;
    offPeakWindow = offPeak;
}

// F16, F18: shifts a copy of each day, so the original usage stays available
// for the "before" prices
UsageDataSet LoadShiftScenario::apply(const UsageDataSet& usage) const {
    UsageDataSet shifted;
    for (DailyUsage day : usage.getCompleteDays()) {
        day.movekWh(peakWindow, offPeakWindow, dailyShiftkWh);
        shifted.addDay(day);
    }
    return shifted;
}
