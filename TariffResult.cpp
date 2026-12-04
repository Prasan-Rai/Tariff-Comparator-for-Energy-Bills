#include "TariffResult.h"
#include <utility>

TariffResult::TariffResult(std::string name, double totalCost,
                             double annualCost, double annualSaving)
    : tariffName(std::move(name)),
      totalCostPound(totalCost),
      annualCostPound(annualCost),
      annualSavingPound(annualSaving) {}

std::string TariffResult::getTariffName() const {
    return tariffName;
}

double TariffResult::getAnnualCost() const {
    return annualCostPound;
}

double TariffResult::getSavings() const {
    return annualSavingPound;
}

double TariffResult::getTotalCost() const {
    return totalCostPound;
}
