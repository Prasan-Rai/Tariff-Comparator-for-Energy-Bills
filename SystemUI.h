#pragma once

#include <string>
#include <vector>
#include "EconomyTariff.h"
#include "FlatTariff.h"
#include "LoadShiftScenario.h"
#include "Tariff.h"
#include "TariffResult.h"
#include "TimeUseTariff.h"
#include "UsageDataSet.h"

class SystemUI {
public:
    void displayMenu() const;
    std::string requestCSVFile() const;
    void displayLoadSummary(const UsageDataSet& usage,
                            const std::vector<std::string>& rejectedRows) const;
    FlatTariff requestFlatTariff() const;
    EconomyTariff requestEconomyTariff() const;
    TimeUseTariff requestTimeUseTariff() const;
    int requestCurrentTariff(const std::vector<Tariff*>& tariffs) const;
    void displayResults(const std::string& title,
                        const std::vector<TariffResult>& results,
                        int validDayCount) const;
    LoadShiftScenario requestLoadShiftDetails() const;
    void displayError(const std::string& message) const;
};