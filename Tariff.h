#pragma once

#include <string>

class UsageReading;
class UsageDataSet;

class Tariff {
private:
    std::string name;
    double standingChargePence;

public:
    Tariff(std::string name, double standingChargePence);
    virtual ~Tariff();

    std::string getName() const;
    double getStandingCharge() const;
    void setName(std::string name);
    void setStandingCharge(double pence);

    virtual double rateAt(const UsageReading& reading) const = 0;
    virtual double cost(const UsageDataSet& usage) const;
    virtual double annualCost(const UsageDataSet& usage) const;
};

