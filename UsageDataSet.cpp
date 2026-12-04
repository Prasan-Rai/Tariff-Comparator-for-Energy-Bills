#include "UsageDataSet.h"

std::vector<DailyUsage> UsageDataSet::getCompleteDays() const {
    return completeDays;
}

void UsageDataSet::addDay(const DailyUsage& day) {
    if (day.isCompleteDay()) {
        completeDays.push_back(day);
    } else {
        incompleteDayCount++;
    }
}

int UsageDataSet::getValidDayCount() const {
    return static_cast<int>(completeDays.size());
}

double UsageDataSet::getTotalkWh() const {
    double total = 0.0;
    for (const DailyUsage& day : completeDays) {
        total += day.getTotalkWh();
    }
    return total;
}

// Dates are "YYYY-MM-DD", so comparing them as text also compares them in time order.
std::string UsageDataSet::getDateRange() const {
    if (completeDays.empty()) {
        return "none";
    }
    std::string first = completeDays[0].getDate();
    std::string last = first;
    for (const DailyUsage& day : completeDays) {
        if (day.getDate() < first) {
            first = day.getDate();
        }
        if (day.getDate() > last) {
            last = day.getDate();
        }
    }
    return first + " to " + last;
}

int UsageDataSet::getExcludedDayCount() const {
    return incompleteDayCount;
}