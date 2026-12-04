#include <iostream>
#include <limits>
#include <stdexcept>
#include "CSVUsageReader.h"
#include "EconomyTariff.h"
#include "Exceptions.h"
#include "FlatTariff.h"
#include "LoadShiftScenario.h"
#include "SystemUI.h"
#include "TariffComparison.h"
#include "TimeUseTariff.h"

template <typename T>
T requestUntilValid(const SystemUI& ui, T (SystemUI::*request)() const)
{
    while (true) {
        try {
            return (ui.*request)();
        } catch (const std::runtime_error& e) {
            ui.displayError(e.what());
            std::cin.clear();
            std::cin.ignore(10000, '\n');
        }
    }
}

int main()
{
    SystemUI ui;
    try {
        ui.displayMenu();
        CSVUsageReader reader;
        UsageDataSet usage = reader.loadCSV(ui.requestCSVFile());
        ui.displayLoadSummary(usage, reader.getRejectedRows());

        FlatTariff flat = requestUntilValid(ui, &SystemUI::requestFlatTariff);
        EconomyTariff economy = requestUntilValid(ui, &SystemUI::requestEconomyTariff);
        TimeUseTariff timeUse = requestUntilValid(ui, &SystemUI::requestTimeUseTariff);

        TariffComparison comparison;
        comparison.addTariff(&flat);
        comparison.addTariff(&economy);
        comparison.addTariff(&timeUse);

        while (true) {
            try {
                comparison.setCurrentTariff(ui.requestCurrentTariff(comparison.listTariffs()));
                break;
            } catch (const InputError& e) {
                ui.displayError(e.what());
            }
        }

        if (usage.getValidDayCount() < 365) {
            std::cout << "Warning: fewer than 365 valid days, annual costs are estimates\n";
        }
        ui.displayResults("Before load shift", comparison.rank(usage), usage.getValidDayCount());

        while (true) {
            try {
                LoadShiftScenario shift = ui.requestLoadShiftDetails();
                UsageDataSet shifted = shift.apply(usage);
                ui.displayResults("After load shift", comparison.rank(shifted), shifted.getValidDayCount());
                break;
            } catch (const std::runtime_error& e) {
                ui.displayError(e.what());
                std::cin.clear();
                std::cin.ignore(10000, '\n');
            }
        }
    } catch (const std::runtime_error& e) {
        ui.displayError(e.what());
        return 1;
    }
    return 0;
}
