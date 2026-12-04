#ifndef USAGEREADING_H
#define USAGEREADING_H

#include <string>

// One half-hourly smart-meter reading: the energy used in the half-hour
// that starts at minuteOfDay on the given date (CSV format, SRS 3.1).
// Eg. 2023-02-12 00:30, 0.195 kWh is UsageReading("2023-02-12", 30, 0.195).
// Rules (checked by the constructor and setkWh, throw InputError):
//   - minuteOfDay is a half-hour slot: 0, 30, - , 1410 (00:00 to 23:30)
//   - kWh is not negative
class UsageReading {
private:
    double kWh;          // energy used in this half-hour, in kWh
    std::string date;    // calendar day, "YYYY-MM-DD"
    int minuteOfDay;     // start of the half-hour, minutes since midnight

public:
    UsageReading(const std::string& date, int minuteOfDay, double kWh);

    std::string getDate() const;
    int getMinuteOfDay() const;
    double getkWh() const;

    // Changes the energy of this reading (used by the load shift, F16).
    void setkWh(double kWh);
};

#endif // USAGEREADING_H