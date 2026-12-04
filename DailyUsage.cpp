#include "DailyUsage.h"
#include "Exceptions.h"
#include <algorithm>
#include <cctype>
#include <ctime>
#include <cstdio>

// Converts a "YYYY-MM-DD" string to a calendar date, including its day of the week.
// Throws InputError if the string is not a real date.
static std::tm toCalendarDate(const std::string& date)
{
    bool validFormat = date.size() == 10 && date[4] == '-' && date[7] == '-';
    for (std::size_t i = 0; validFormat && i < date.size(); i++) {
        if (i != 4 && i != 7 && !std::isdigit(static_cast<unsigned char>(date[i]))) {
            validFormat = false;
        }
    }
    if (!validFormat) {
        throw InputError("Date must be in the format YYYY-MM-DD: " + date);
    }

    int year = std::stoi(date.substr(0, 4));
    int month = std::stoi(date.substr(5, 2));
    int day = std::stoi(date.substr(8, 2));

    std::tm calendar = {};
    calendar.tm_year = year - 1900;   // std::tm counts years from 1900
    calendar.tm_mon = month - 1;      // and months from 0
    calendar.tm_mday = day;
    calendar.tm_hour = 12;
    calendar.tm_isdst = -1;

    // mktime fills in tm_wday (0 = Sunday) and rolls invalid dates over,
    // e.g. 30 Feb becomes 2 Mar, so any change means the date was not real
    if (std::mktime(&calendar) == -1
        || calendar.tm_year != year - 1900
        || calendar.tm_mon != month - 1
        || calendar.tm_mday != day) {
        throw InputError("Not a valid calendar date: " + date);
    }
    return calendar;
}

DailyUsage::DailyUsage(const std::string& date)
    : date(date), springChange(false), autumnChange(false)
{
    std::tm calendar = toCalendarDate(date);

    // UK clocks change on the last Sunday of March and of October.
    // Both months have 31 days, so their last Sunday always falls on the 25th or later.
    bool lastSundayOfMonth = calendar.tm_wday == 0 && calendar.tm_mday >= 25;
    springChange = lastSundayOfMonth && calendar.tm_mon == 2;   // March
    autumnChange = lastSundayOfMonth && calendar.tm_mon == 9;   // October
}

std::string DailyUsage::getDate() const {
    return date;
}

std::vector<UsageReading> DailyUsage::getReadings() const {
    return readings;
}

void DailyUsage::addReading(const UsageReading& r) {
    if (r.getDate() != date) {
        throw InputError("Reading for " + r.getDate() + " cannot be added to day " + date);
    }

    // F3: 01:00 and 01:30 occur twice on the autumn clock-change day (BST, then GMT)
    int minute = r.getMinuteOfDay();
    int allowed = (autumnChange && (minute == 60 || minute == 90)) ? 2 : 1;
    int alreadyStored = 0;
    for (const UsageReading& existing : readings) {
        if (existing.getMinuteOfDay() == minute) {
            alreadyStored++;
        }
    }
    if (alreadyStored >= allowed) {
        char time[6];
        std::snprintf(time, sizeof(time), "%02d:%02d", minute / 60, minute % 60);
        throw InputError("Duplicate timestamp " + date + " " + time);
    }
    readings.push_back(r);
}

bool DailyUsage::isCompleteDay() const {
    int expected = 48;
    if (springChange) {
        expected = 46;
    } else if (autumnChange) {
        expected = 50;
    }
    return getReadingCount() == expected;
}

int DailyUsage::getReadingCount() const {
    return static_cast<int>(readings.size());
}

double DailyUsage::getTotalkWh() const {
    double total = 0.0;
    for (const UsageReading& r : readings) {
        total += r.getkWh();
    }
    return total;
}

// D4: every reading in 'from' is scaled by the same factor, and the kWh moved
// is shared equally between the readings in 'to'. The day's total is unchanged.
double DailyUsage::movekWh(const TimeWindow& from, const TimeWindow& to, double maxkWh)
{
    if (maxkWh < 0) {
        throw InputError("Amount of kWh to move cannot be negative");
    }
    if (from.overlap(to)) {
        throw InputError("Peak and off-peak windows must not overlap");
    }

    double fromkWh = 0.0;
    int toCount = 0;
    for (const UsageReading& r : readings) {
        if (from.contains(r.getMinuteOfDay())) {
            fromkWh += r.getkWh();
        }
        if (to.contains(r.getMinuteOfDay())) {
            toCount++;
        }
    }

    // Nothing to move, or no readings to move it into
    // (e.g. a 01:00-02:00 window on the spring clock-change day)
    if (fromkWh <= 0.0 || toCount == 0) {
        return 0.0;
    }

    double moved = std::min(maxkWh, fromkWh);
    double scale = (fromkWh - moved) / fromkWh;
    double share = moved / toCount;

    for (UsageReading& r : readings) {
        if (from.contains(r.getMinuteOfDay())) {
            r.setkWh(r.getkWh() * scale);
        } else if (to.contains(r.getMinuteOfDay())) {
            r.setkWh(r.getkWh() + share);
        }
    }
    return moved;
}