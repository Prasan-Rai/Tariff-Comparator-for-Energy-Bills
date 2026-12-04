#pragma once

#include <string>

class TariffResult {
private:
    std::string tariffName;
    double totalCostPound;
    double annualCostPound;
    double annualSavingPound;

public:
    TariffResult(std::string name, double totalCost,
                 double annualCost, double annualSaving);

    std::string getTariffName() const;
    double getAnnualCost() const;
    double getSavings() const;
    double getTotalCost() const;
};
