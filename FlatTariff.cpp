#include "FlatTariff.h"
#include "UsageReading.h"
#include "Exceptions.h"

FlatTariff::FlatTariff(double unitRatePence, double standingChargePence)
    : Tariff("Flat Tariff", standingChargePence), unitRatePence(unitRatePence) {
    if (unitRatePence < 0) {
        throw TariffError("Unit rate cannot be negative");
    }
}

double FlatTariff::rateAt(const UsageReading& /*reading*/) const {
    return unitRatePence;
}

double FlatTariff::getUnitRate() const {
    return unitRatePence;
}

void FlatTariff::setUnitRate(double pence) {
    if (pence < 0) {
        throw TariffError("Unit rate cannot be negative");
    }
    unitRatePence = pence;
}
