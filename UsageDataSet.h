#ifndef USAGEDATASET_H
#define USAGEDATASET_H

#include <string>
#include <vector>
#include "DailyUsage.h"

// The loaded usage data: the complete days used for pricing, and a count of the incomplete days that were left out (F4, F5).
// Totals and the date range cover complete (valid) days only (F6, D2).
class UsageDataSet {
private:
    std::vector<DailyUsage> completeDays;   // valid days, in the order added
    int incompleteDayCount = 0;             // days left out of pricing (F5)

public:
    std::vector<DailyUsage> getCompleteDays() const;

    // Stores the day if it is complete, otherwise only counts it as excluded (F5).
    void addDay(const DailyUsage& day);

    int getValidDayCount() const;

    // Total kWh of the valid days (F6).
    double getTotalkWh() const;

    // First to last valid day, E.G. "2013-01-01 to 2013-12-31" (F6).
    // Returns "none" if there are no valid days.
    std::string getDateRange() const;

    int getExcludedDayCount() const;
};

#endif // USAGEDATASET_H