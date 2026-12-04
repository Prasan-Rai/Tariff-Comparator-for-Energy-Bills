// Tariff.cpp
#include "Tariff.h"
#include "UsageDataSet.h"
#include "DailyUsage.h"
#include "UsageReading.h"
#include <utility>
#include "Exceptions.h"

Tariff::Tariff(std::string name, double standingChargePence)
    : name(std::move(name)), standingChargePence(standingChargePence) {
    if (standingChargePence < 0) {
        throw TariffError("Standing charge cannot be negative");
    }
}


Tariff::~Tariff() = default;

std::string Tariff::getName() const {
    return name;
}

double Tariff::getStandingCharge() const {
    return standingChargePence;
}

void Tariff::setName(std::string newName) {
    name = std::move(newName);
}

void Tariff::setStandingCharge(double pence) {
    if (pence < 0) {
        throw TariffError("Standing charge cannot be negative");
    }
    standingChargePence = pence;
}

double Tariff::cost(const UsageDataSet& usage) const {
    double totalPence = 0.0;
    const auto days = usage.getCompleteDays();
    for (const auto& day : days) {
        totalPence += standingChargePence;
        for (const auto& reading : day.getReadings()) {
            totalPence += reading.getkWh() * rateAt(reading);
        }
    }
    return totalPence / 100.0; // Pounds
}

double Tariff::annualCost(const UsageDataSet& usage) const {
    int validDays = usage.getValidDayCount();
    // D6: no complete days -> nothing to price; never divide by zero
    if (validDays <= 0) {
        throw UsageFileError("No complete days to price for tariff " + name);
    }
    return (cost(usage) / validDays) * 365.0;
}
