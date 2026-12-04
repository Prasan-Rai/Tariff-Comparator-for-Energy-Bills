#include "SystemUI.h"
#include <iomanip>
#include <iostream>

void SystemUI::displayMenu() const {
    std::cout << "\n=== Energy Tariff & Load Shift Menu ===\n"
              << "1. Load CSV Usage Data\n"
              << "2. Compare Tariff\n"
              << "3. Simulate Load Shift\n"
              << "0. Exit\n";
}

std::string SystemUI::requestCSVFile() const {
    std::string path;
    std::cout << "Enter CSV file path: ";
    std::cin >> path;
    return path;
}

void SystemUI::displayLoadSummary(const UsageDataSet& usage,
                                    const std::vector<std::string>& rejectedRows) const {
    std::cout << "Valid days: " << usage.getValidDayCount()
              << " | Excluded days: " << usage.getExcludedDayCount()
              << " | Date range: " << usage.getDateRange()
              << " | Rejected rows: " << rejectedRows.size() << "\n";
}

FlatTariff SystemUI::requestFlatTariff() const {
    double unitRate = 0.0, standing = 0.0;
    std::cout << "Enter flat unit rate (p/kWh) and standing charge (p/day): ";
    std::cin >> unitRate >> standing;
    return FlatTariff(unitRate, standing);
}

EconomyTariff SystemUI::requestEconomyTariff() const {
    double dayRate = 0.0, nightRate = 0.0, standing = 0.0;
    int startMin = 0, endMin = 0;
    std::cout << "Enter day rate, night rate, standing charge (pence), night start & end minute: ";
    std::cin >> dayRate >> nightRate >> standing >> startMin >> endMin;
    return EconomyTariff(dayRate, nightRate, standing, TimeWindow(startMin, endMin));
}

TimeUseTariff SystemUI::requestTimeUseTariff() const {
    std::string name;
    double standing = 0.0;
    int bandCount = 0;
    std::cout << "Enter tariff name, standing charge (pence), and number of bands: ";
    std::cin >> name >> standing >> bandCount;

    std::vector<TimeBand> bands;
    for (int i = 0; i < bandCount; ++i) {
        int s = 0, e = 0;
        double r = 0.0;
        std::cout << "Band " << (i + 1) << " start minute, end minute, rate (p/kWh): ";
        std::cin >> s >> e >> r;
        bands.emplace_back(TimeWindow(s, e), r);
    }
    return TimeUseTariff(name, standing, bands);
}

int SystemUI::requestCurrentTariff(const std::vector<Tariff*>& tariffs) const {
    for (size_t i = 0; i < tariffs.size(); ++i) {
        std::cout << i << ": " << (tariffs[i] ? tariffs[i]->getName() : "Null") << "\n";
    }
    int idx = 0;
    std::cout << "Select current tariff index: ";
    std::cin >> idx;
    return idx;
}

void SystemUI::displayResults(const std::string& title,
                              const std::vector<TariffResult>& results,
                              int validDayCount) const {
    std::cout << "\n--- " << title << " (" << validDayCount << " valid days) ---\n";
    std::cout << std::fixed << std::setprecision(2);
    for (size_t i = 0; i < results.size(); ++i) {
        std::cout << (i + 1) << ". " << results[i].getTariffName()
                  << " | Period Cost: £" << results[i].getTotalCost()
                  << " | Annualised: £" << results[i].getAnnualCost()
                  << " | Annual Saving: £" << results[i].getSavings() << "\n";
    }
}

LoadShiftScenario SystemUI::requestLoadShiftDetails() const {
    double kwh = 0.0;
    int pStart = 0, pEnd = 0, oStart = 0, oEnd = 0;
    std::cout << "Enter daily shift kWh, peak (start end min), off-peak (start end min): ";
    std::cin >> kwh >> pStart >> pEnd >> oStart >> oEnd;
    return LoadShiftScenario(kwh, TimeWindow(pStart, pEnd), TimeWindow(oStart, oEnd));
}

void SystemUI::displayError(const std::string& message) const {
    std::cerr << "Error: " << message << "\n";
}