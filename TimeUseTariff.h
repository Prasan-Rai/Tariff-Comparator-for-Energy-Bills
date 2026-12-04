#pragma once

#include <string>
#include <vector>
#include "Tariff.h"
#include "TimeBand.h"

class UsageReading;

class TimeUseTariff : public Tariff {
private:
    std::vector<TimeBand> bands;
    void validateBands(const std::vector<TimeBand>& bands) const;

protected:
    void setBands(std::vector<TimeBand> bands);

public:
    TimeUseTariff(std::string name, double standingChargePence,
                  std::vector<TimeBand> bands);

    std::vector<TimeBand> getBands() const;
    double rateAt(const UsageReading& reading) const override;
};