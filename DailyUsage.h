#ifndef DAILYUSAGE_H
#define DAILYUSAGE_H

#include <string>
#include <vector>
#include "UsageReading.h"
#include "TimeWindow.h"

// All half-hourly readings for one UK calendar day (F4).
// A day is complete with 48 readings, 46 on the spring clock-change day(As hours move backwards, therefore 2 30 minute readings lost)
// (last Sunday of March) or 50 on the autumn one (last Sunday of October) (As hours move forwards, therefore 2 30 minute readins gained).
class DailyUsage {
private:
    std::string date;                     // calendar day, "YYYY-MM-DD"
    bool springChange;                    // true on the last Sunday of March
    bool autumnChange;                    // true on the last Sunday of October
    std::vector<UsageReading> readings;   // readings for this day, in the order added

public:
    // Throws InputError if the date is not a valid "YYYY-MM-DD" calendar date.
    DailyUsage(const std::string& date);

    std::string getDate() const;
    std::vector<UsageReading> getReadings() const;

    // Adds a reading to this day.
    // Throws InputError if the reading is for a different date, or if its time is already stored (F3): each time may appear once, except 01:00 and
    // 01:30 on the autumn clock-change day, which could appear twice.
    void addReading(const UsageReading& r);

    // True if the day has exactly the expected number of readings: 48, 46 or 50 (F4).
    bool isCompleteDay() const;

    int getReadingCount() const;
    double getTotalkWh() const;

    // Moves up to maxkWh of the usage inside 'from' into the readings inside 'to' (F16, D4).
    // Returns the kWh actually moved.
    // Throws InputError if maxkWh is negative or the two windows overlap.
    double movekWh(const TimeWindow& from, const TimeWindow& to, double maxkWh);
};

#endif // DAILYUSAGE_H