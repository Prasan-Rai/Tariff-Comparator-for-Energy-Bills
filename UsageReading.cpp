#include "UsageReading.h"
#include "Exceptions.h"

// Creates a reading and checks f it is valid.
UsageReading::UsageReading(const std::string& date, int minuteOfDay, double kWh)
    : kWh(kWh), date(date), minuteOfDay(minuteOfDay)
{
    if (minuteOfDay < 0 || minuteOfDay > 1410 || minuteOfDay % 30 != 0) {
        throw InputError("Reading time must be on the hour or half-hour, between 00:00 and 23:30");
    }
    if (kWh < 0) {
        throw InputError("Reading kWh cannot be negative");
    }
}

std::string UsageReading::getDate() const {
    return date;
}

int UsageReading::getMinuteOfDay() const {
    return minuteOfDay;
}

double UsageReading::getkWh() const {
    return kWh;
}

// Checks the new value before storing it, so a reading can never hold
// a negative kWh (D4: no reading can go negative after a load shift).
void UsageReading::setkWh(double kWh) {
    if (kWh < 0) {
        throw InputError("Reading kWh cannot be negative");
    }
    this->kWh = kWh;   // this->kWh=field; kWh=parameter
}