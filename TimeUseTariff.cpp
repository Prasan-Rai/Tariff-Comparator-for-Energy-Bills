#include "TimeUseTariff.h"
#include "Exceptions.h"
#include "UsageReading.h"
#include <utility>

TimeUseTariff::TimeUseTariff(std::string name, double standingChargePence,
                               std::vector<TimeBand> bands)
    : Tariff(std::move(name), standingChargePence), bands(std::move(bands)) {
    validateBands(this->bands);
}

// F9: 1 to 4 bands covering all 24 hours;
// F10: no overlaps or gaps
// (half-hour boundaries are already enforced by TimeWindow, D8)
void TimeUseTariff::validateBands(const std::vector<TimeBand>& candidateBands) const {
    if (candidateBands.empty() || candidateBands.size() > 4) {
        throw TariffError("A time-of-use tariff needs 1 to 4 time bands");
    }
    int coveredMinutes = 0;
    for (size_t i = 0; i < candidateBands.size(); ++i) {
        coveredMinutes += candidateBands[i].getWindow().lengthMinute();
        for (size_t j = i + 1; j < candidateBands.size(); ++j) {
            if (candidateBands[i].getWindow().overlap(candidateBands[j].getWindow())) {
                throw TariffError("Time bands overlap");
            }
        }
    }
    // With no overlaps, bands totalling exactly 1440 minutes leave no gaps
    if (coveredMinutes != 1440) {
        throw TariffError("Time bands must cover all 24 hours with no gaps");
    }
}

std::vector<TimeBand> TimeUseTariff::getBands() const {
    return bands;
}

void TimeUseTariff::setBands(std::vector<TimeBand> newBands) {
    validateBands(newBands);
    bands = std::move(newBands);
}

double TimeUseTariff::rateAt(const UsageReading& reading) const {
    for (const auto& band : bands) {
        if (band.getWindow().contains(reading.getMinuteOfDay())) {
            return band.getRate();
        }
    }
    throw TariffError("No matching time band for reading minute");
}
