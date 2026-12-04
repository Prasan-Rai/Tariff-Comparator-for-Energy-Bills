#include "TariffComparison.h"
#include "Exceptions.h"
#include <algorithm>
#include <string>

// F12-F15: price every tariff on the same usage, cheapest first, with savings against the user's current tariff
std::vector<TariffResult> TariffComparison::rank(const UsageDataSet& usage) const {
    std::vector<TariffResult> results;
    if (tariffs.empty()) {
        return results;
    }

    double currentAnnual = tariffs[currentTariffIndex]->annualCost(usage);
    for (const Tariff* t : tariffs) {
        double annual = t->annualCost(usage);
        results.emplace_back(t->getName(), t->cost(usage), annual, currentAnnual - annual);
    }

    // F14: stable_sort keeps tariffs with equal cost in the order they were entered
    std::stable_sort(results.begin(), results.end(),
                     [](const TariffResult& a, const TariffResult& b) {
                         return a.getAnnualCost() < b.getAnnualCost();
                     });
    return results;
}

std::vector<Tariff*> TariffComparison::listTariffs() const {
    return tariffs;
}

void TariffComparison::addTariff(Tariff* tariff) {
    if (tariff == nullptr) {
        throw InputError("Cannot add an empty tariff");
    }
    tariffs.push_back(tariff);
}

void TariffComparison::setCurrentTariff(int index) {
    if (index < 0 || index >= static_cast<int>(tariffs.size())) {
        throw InputError("No tariff at position " + std::to_string(index));
    }
    currentTariffIndex = index;
}
