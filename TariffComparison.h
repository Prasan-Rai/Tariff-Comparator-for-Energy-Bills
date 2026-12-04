#pragma once

#include <vector>
#include "Tariff.h"
#include "TariffResult.h"
#include "UsageDataSet.h"

class TariffComparison {
private:
    std::vector<Tariff*> tariffs;
    int currentTariffIndex = 0;

public:
    std::vector<TariffResult> rank(const UsageDataSet& usage) const;
    std::vector<Tariff*> listTariffs() const;
    void addTariff(Tariff* tariff);
    void setCurrentTariff(int index);
};
