#pragma once

#include "Tariff.h"

class UsageReading;

class FlatTariff : public Tariff {
private:
    double unitRatePence;

public:
    FlatTariff(double unitRatePence, double standingChargePence);

    double rateAt(const UsageReading& reading) const override;
    double getUnitRate() const;
    void setUnitRate(double pence);
};
