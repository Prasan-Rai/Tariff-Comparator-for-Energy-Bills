#include <iostream>
#include <string>
#include "Exceptions.h"
#include "TimeWindow.h"
#include "UsageReading.h"
#include "DailyUsage.h"
#include "UsageDataSet.h"
#include "CSVUsageReader.h"
#include <fstream>
#include <iomanip>
#include <sstream>



//might need to use this
//#include "CSVUsageReader.h"
//#include "DailyUsage.h"
#include "EconomyTariff.h"
#include "Exceptions.h"
#include "FlatTariff.h"
#include "LoadShiftScenario.h"
#include "SystemUI.h"
#include "Tariff.h"
#include "TariffComparison.h"
#include "TariffResult.h"
#include "TimeBand.h"
#include "TimeUseTariff.h"
#include "UsageDataSet.h"
#include "UsageReading.h"
#include "SystemUI.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>
#define BOOST_TEST_MODULE group09Tests
#include <boost/test/included/unit_test.hpp>

// =====================================================================
// Exceptions (Exceptions.h)
// =====================================================================
BOOST_AUTO_TEST_SUITE(ExceptionsTests)

// Every custom exception can be caught as std::runtime_error (N4)
BOOST_AUTO_TEST_CASE(test_all_derive_from_runtime_error)
{
    BOOST_CHECK_THROW(throw UsageFileError("file error"), std::runtime_error);
    BOOST_CHECK_THROW(throw RowFormatError(5, "bad row"), std::runtime_error);
    BOOST_CHECK_THROW(throw TariffError("tariff error"), std::runtime_error);
    BOOST_CHECK_THROW(throw InputError("input error"), std::runtime_error);
}

// what() returns the message passed to the constructor
BOOST_AUTO_TEST_CASE(test_messages)
{
    UsageFileError usageError("File not found: usage.csv");
    TariffError tariffError("Bands overlap");
    InputError inputError("Time must be on the half-hour");

    BOOST_CHECK_EQUAL(std::string(usageError.what()), "File not found: usage.csv");
    BOOST_CHECK_EQUAL(std::string(tariffError.what()), "Bands overlap");
    BOOST_CHECK_EQUAL(std::string(inputError.what()), "Time must be on the half-hour");
}

// RowFormatError stores the line number and the reason (F3)
BOOST_AUTO_TEST_CASE(test_row_format_error)
{
    RowFormatError rowError(12, "kWh is negative");

    BOOST_CHECK_EQUAL(rowError.getLineNumber(), 12);
    BOOST_CHECK_EQUAL(std::string(rowError.what()), "kWh is negative");
}

// A specific type can also be caught as itself
BOOST_AUTO_TEST_CASE(test_specific_types)
{
    BOOST_CHECK_THROW(throw RowFormatError(3, "bad timestamp"), RowFormatError);
    BOOST_CHECK_THROW(throw InputError("bad window"), InputError);
}

BOOST_AUTO_TEST_SUITE_END()



// =====================================================================
// TimeWindow
// =====================================================================
BOOST_AUTO_TEST_SUITE(TimeWindowTests)

// Constructor stores start and end; getters return them
BOOST_AUTO_TEST_CASE(test_constructor_and_getters)
{
    TimeWindow night(0, 420);          // 00:00-07:00
    BOOST_CHECK_EQUAL(night.getStart(), 0);
    BOOST_CHECK_EQUAL(night.getEnd(), 420);
}

// Start minute is inside, end minute is not
BOOST_AUTO_TEST_CASE(test_contains)
{
    TimeWindow night(0, 420);          // 00:00-07:00
    BOOST_CHECK(night.contains(0));    // 00:00 - start, inside
    BOOST_CHECK(night.contains(210));  // 03:30 - middle, inside
    BOOST_CHECK(night.contains(390));  // 06:30 - last half-hour, inside
    BOOST_CHECK(!night.contains(420)); // 07:00 - end, NOT inside
    BOOST_CHECK(!night.contains(600)); // 10:00 - outside
}

// A window ending at 24:00 (1440) contains the last reading of the day
BOOST_AUTO_TEST_CASE(test_end_of_day_window)
{
    TimeWindow evening(1140, 1440);    // 19:00-24:00
    BOOST_CHECK(evening.contains(1410));   // 23:30 inside
    BOOST_CHECK(!evening.contains(1110));  // 18:30 outside
    BOOST_CHECK_EQUAL(evening.lengthMinute(), 300);
}

// Overlap: sharing any minute = true; only touching = false
BOOST_AUTO_TEST_CASE(test_overlap)
{
    TimeWindow night(0, 420);          // 00:00-07:00
    TimeWindow early(360, 540);        // 06:00-09:00
    TimeWindow morning(420, 540);      // 07:00-09:00
    TimeWindow peak(960, 1140);        // 16:00-19:00

    BOOST_CHECK(night.overlap(early));     // share 06:00-07:00
    BOOST_CHECK(early.overlap(night));     // works both ways
    BOOST_CHECK(!night.overlap(morning));  // only touch at 07:00
    BOOST_CHECK(!night.overlap(peak));     // far apart
    BOOST_CHECK(night.overlap(night));     // a window overlaps itself
}

// Length = end - start
BOOST_AUTO_TEST_CASE(test_length)
{
    BOOST_CHECK_EQUAL(TimeWindow(0, 420).lengthMinute(), 420);     // 7 hours (E7)
    BOOST_CHECK_EQUAL(TimeWindow(960, 1140).lengthMinute(), 180);  // 3 hours
    BOOST_CHECK_EQUAL(TimeWindow(0, 1440).lengthMinute(), 1440);   // whole day
}

// Invalid windows throw InputError (D8; half-hour rule for F10, F17)
BOOST_AUTO_TEST_CASE(test_invalid_windows)
{
    BOOST_CHECK_THROW(TimeWindow(15, 420), InputError);   // 00:15 not on half-hour
    BOOST_CHECK_THROW(TimeWindow(0, 425), InputError);    // 07:05 not on half-hour
    BOOST_CHECK_THROW(TimeWindow(-30, 420), InputError);  // before 00:00
    BOOST_CHECK_THROW(TimeWindow(0, 1470), InputError);   // after 24:00
    BOOST_CHECK_THROW(TimeWindow(420, 0), InputError);    // end before start (crosses midnight, D7)
    BOOST_CHECK_THROW(TimeWindow(60, 60), InputError);    // zero length
}

BOOST_AUTO_TEST_SUITE_END()


// =====================================================================
// UsageReading
// =====================================================================
BOOST_AUTO_TEST_SUITE(UsageReadingTests)

// Constructor stores date, minute and kWh; getters return them
BOOST_AUTO_TEST_CASE(test_constructor_and_getters)
{
    UsageReading r("2013-01-01", 30, 0.195);   // 2013-01-01 00:30, 0.195 kWh
    BOOST_CHECK_EQUAL(r.getDate(), "2013-01-01");
    BOOST_CHECK_EQUAL(r.getMinuteOfDay(), 30);
    BOOST_CHECK_EQUAL(r.getkWh(), 0.195);
}

// Boundary values are allowed: first and last slot of the day, zero kWh
BOOST_AUTO_TEST_CASE(test_boundary_values)
{
    UsageReading first("2013-01-01", 0, 0.0);      // 00:00, no usage
    UsageReading last("2013-01-01", 1410, 1.5);    // 23:30
    BOOST_CHECK_EQUAL(first.getMinuteOfDay(), 0);
    BOOST_CHECK_EQUAL(first.getkWh(), 0.0);
    BOOST_CHECK_EQUAL(last.getMinuteOfDay(), 1410);
}

// setkWh changes the stored value
BOOST_AUTO_TEST_CASE(test_setkWh)
{
    UsageReading r("2013-01-01", 60, 0.5);
    r.setkWh(0.25);
    BOOST_CHECK_EQUAL(r.getkWh(), 0.25);
}

// Invalid readings throw InputError
BOOST_AUTO_TEST_CASE(test_invalid_readings)
{
    BOOST_CHECK_THROW(UsageReading("2013-01-01", 15, 0.2), InputError);    // 00:15 not a half-hour slot
    BOOST_CHECK_THROW(UsageReading("2013-01-01", 1440, 0.2), InputError);  // 24:00 is not a slot start
    BOOST_CHECK_THROW(UsageReading("2013-01-01", -30, 0.2), InputError);   // before 00:00
    BOOST_CHECK_THROW(UsageReading("2013-01-01", 30, -0.1), InputError);   // negative kWh
}

// setkWh rejects a negative value and keeps the old one
BOOST_AUTO_TEST_CASE(test_setkWh_negative)
{
    UsageReading r("2013-01-01", 60, 0.5);
    BOOST_CHECK_THROW(r.setkWh(-1.0), InputError);
    BOOST_CHECK_EQUAL(r.getkWh(), 0.5);   // unchanged
}

BOOST_AUTO_TEST_SUITE_END()


// =====================================================================
// DailyUsage
// =====================================================================

// Builds a day with 'count' readings of 'kWh' each, one per half-hour from 00:00.
// Counts above 48 wrap round to 00:00 again (used for the 50-reading autumn day).
// Readings 49 and 50 repeat 01:00 and 01:30, as on the autumn clock-change day.
static DailyUsage makeDay(const std::string& date, int count, double kWh)
{
    DailyUsage day(date);
    for (int i = 0; i < count; i++) {
        int minute = (i < 48) ? i * 30 : (i == 48 ? 60 : 90);
        day.addReading(UsageReading(date, minute, kWh));
    }
    return day;
}

// Total kWh of the readings that fall inside a window.
static double kWhInWindow(const DailyUsage& day, const TimeWindow& window)
{
    double total = 0.0;
    for (const UsageReading& r : day.getReadings()) {
        if (window.contains(r.getMinuteOfDay())) {
            total += r.getkWh();
        }
    }
    return total;
}

BOOST_AUTO_TEST_SUITE(DailyUsageTests)

// A new day stores its date and starts with no readings
BOOST_AUTO_TEST_CASE(test_constructor_empty_day)
{
    DailyUsage day("2013-01-01");
    BOOST_CHECK_EQUAL(day.getDate(), "2013-01-01");
    BOOST_CHECK_EQUAL(day.getReadingCount(), 0);
    BOOST_CHECK_SMALL(day.getTotalkWh(), 1e-9);
    BOOST_CHECK(!day.isCompleteDay());
}

// Readings are stored and their kWh added up
BOOST_AUTO_TEST_CASE(test_add_readings_and_total)
{
    DailyUsage day("2013-01-01");
    day.addReading(UsageReading("2013-01-01", 0, 0.5));
    day.addReading(UsageReading("2013-01-01", 30, 0.25));
    day.addReading(UsageReading("2013-01-01", 60, 0.25));

    BOOST_CHECK_EQUAL(day.getReadingCount(), 3);
    BOOST_CHECK_EQUAL(day.getReadings().size(), 3u);
    BOOST_CHECK_EQUAL(day.getReadings()[0].getMinuteOfDay(), 0);
    BOOST_CHECK_SMALL(day.getTotalkWh() - 1.0, 1e-9);
}

// Ordinary day: complete with exactly 48 readings (F4)
BOOST_AUTO_TEST_CASE(test_complete_normal_day)
{
    BOOST_CHECK(makeDay("2013-01-01", 48, 0.5).isCompleteDay());
    BOOST_CHECK(!makeDay("2013-01-01", 47, 0.5).isCompleteDay());
}

// Spring clock-change day (last Sunday of March 2013): complete with 46 (F4)
BOOST_AUTO_TEST_CASE(test_complete_spring_day)
{
    BOOST_CHECK(makeDay("2013-03-31", 46, 0.5).isCompleteDay());
    BOOST_CHECK(!makeDay("2013-03-31", 48, 0.5).isCompleteDay());
}

// Autumn clock-change day (last Sunday of October 2013): complete with 50 (F4)
BOOST_AUTO_TEST_CASE(test_complete_autumn_day)
{
    BOOST_CHECK(makeDay("2013-10-27", 50, 0.5).isCompleteDay());
    BOOST_CHECK(!makeDay("2013-10-27", 48, 0.5).isCompleteDay());
}

// A Sunday in March that is not the last one is an ordinary 48-reading day
BOOST_AUTO_TEST_CASE(test_sunday_not_last)
{
    BOOST_CHECK(makeDay("2013-03-24", 48, 0.5).isCompleteDay());
    BOOST_CHECK(!makeDay("2013-03-24", 46, 0.5).isCompleteDay());
}

// A reading for another date is rejected and not stored
BOOST_AUTO_TEST_CASE(test_add_reading_wrong_date)
{
    DailyUsage day("2013-01-01");
    BOOST_CHECK_THROW(day.addReading(UsageReading("2013-01-02", 0, 0.5)), InputError);
    BOOST_CHECK_EQUAL(day.getReadingCount(), 0);
}

// Dates that are badly formatted or not real throw InputError
BOOST_AUTO_TEST_CASE(test_invalid_dates)
{
    BOOST_CHECK_THROW(DailyUsage("2013-13-01"), InputError);   // month 13
    BOOST_CHECK_THROW(DailyUsage("2013-02-30"), InputError);   // 30 February
    BOOST_CHECK_THROW(DailyUsage("20130101"), InputError);     // no dashes
    BOOST_CHECK_THROW(DailyUsage("2013-1-01"), InputError);    // month not 2 digits
    BOOST_CHECK_THROW(DailyUsage("abcd-ef-gh"), InputError);   // not numbers
    BOOST_CHECK_THROW(DailyUsage(""), InputError);             // empty
}

// Moves X kWh from peak to off-peak; the day's total is unchanged (F16, D4)
BOOST_AUTO_TEST_CASE(test_movekWh_moves_x)
{
    DailyUsage day = makeDay("2013-01-01", 48, 0.5);   // 24.0 kWh
    TimeWindow peak(960, 1140);                        // 16:00-19:00: 6 readings, 3.0 kWh
    TimeWindow offPeak(0, 420);                        // 00:00-07:00: 14 readings, 7.0 kWh

    double moved = day.movekWh(peak, offPeak, 2.0);

    BOOST_CHECK_SMALL(moved - 2.0, 1e-9);
    BOOST_CHECK_SMALL(kWhInWindow(day, peak) - 1.0, 1e-9);
    BOOST_CHECK_SMALL(kWhInWindow(day, offPeak) - 9.0, 1e-9);
    BOOST_CHECK_SMALL(day.getTotalkWh() - 24.0, 1e-9);

    // Every peak reading scaled by the same factor: 0.5 x (1.0 / 3.0)
    for (const UsageReading& r : day.getReadings()) {
        if (peak.contains(r.getMinuteOfDay())) {
            BOOST_CHECK_SMALL(r.getkWh() - 0.5 / 3.0, 1e-9);
        }
    }
}

// F16 example: X = 2 with only 1.5 kWh of peak usage moves 1.5 kWh
BOOST_AUTO_TEST_CASE(test_movekWh_caps_at_peak_usage)
{
    DailyUsage day = makeDay("2013-01-01", 48, 0.5);
    TimeWindow peak(960, 1050);                        // 16:00-17:30: 3 readings, 1.5 kWh
    TimeWindow offPeak(0, 420);

    double moved = day.movekWh(peak, offPeak, 2.0);

    BOOST_CHECK_SMALL(moved - 1.5, 1e-9);
    BOOST_CHECK_SMALL(kWhInWindow(day, peak), 1e-9);   // no reading goes negative
    BOOST_CHECK_SMALL(kWhInWindow(day, offPeak) - 8.5, 1e-9);
    BOOST_CHECK_SMALL(day.getTotalkWh() - 24.0, 1e-9);
}

// No readings in the off-peak window: nothing moves
BOOST_AUTO_TEST_CASE(test_movekWh_no_offpeak_readings)
{
    DailyUsage day("2013-01-01");
    for (int minute = 960; minute < 1140; minute += 30) {
        day.addReading(UsageReading("2013-01-01", minute, 0.5));   // peak readings only
    }

    double moved = day.movekWh(TimeWindow(960, 1140), TimeWindow(0, 420), 2.0);

    BOOST_CHECK_SMALL(moved, 1e-9);
    BOOST_CHECK_SMALL(day.getTotalkWh() - 3.0, 1e-9);
}

// Negative X or overlapping windows throw InputError (F17)
BOOST_AUTO_TEST_CASE(test_movekWh_invalid_input)
{
    DailyUsage day = makeDay("2013-01-01", 48, 0.5);
    BOOST_CHECK_THROW(day.movekWh(TimeWindow(960, 1140), TimeWindow(0, 420), -1.0), InputError);
    BOOST_CHECK_THROW(day.movekWh(TimeWindow(0, 420), TimeWindow(360, 540), 1.0), InputError);
    BOOST_CHECK_SMALL(day.getTotalkWh() - 24.0, 1e-9);   // unchanged
}

// A time can be stored once; only 01:00 and 01:30 on the autumn day may repeat (F3)
BOOST_AUTO_TEST_CASE(test_duplicate_readings)
{
    DailyUsage day("2013-01-01");
    day.addReading(UsageReading("2013-01-01", 60, 0.5));
    BOOST_CHECK_THROW(day.addReading(UsageReading("2013-01-01", 60, 0.5)), InputError);
    BOOST_CHECK_EQUAL(day.getReadingCount(), 1);

    DailyUsage autumn("2013-10-27");
    autumn.addReading(UsageReading("2013-10-27", 60, 0.5));
    autumn.addReading(UsageReading("2013-10-27", 60, 0.5));
    BOOST_CHECK_THROW(autumn.addReading(UsageReading("2013-10-27", 60, 0.5)), InputError);
    autumn.addReading(UsageReading("2013-10-27", 120, 0.5));
    BOOST_CHECK_THROW(autumn.addReading(UsageReading("2013-10-27", 120, 0.5)), InputError);
    BOOST_CHECK_EQUAL(autumn.getReadingCount(), 3);
}

BOOST_AUTO_TEST_SUITE_END()



// ---------- FlatTariff (F7, F12, F13; (also tests Tariff::cost / annualCost)) ------- //
BOOST_AUTO_TEST_SUITE(FlatTariffTests)

BOOST_AUTO_TEST_CASE(test_constructor_and_getters)
{
    FlatTariff flat(25.36, 51.45);
    BOOST_CHECK_EQUAL(flat.getName(), "Flat Tariff");
    BOOST_CHECK_EQUAL(flat.getUnitRate(), 25.36);
    BOOST_CHECK_EQUAL(flat.getStandingCharge(), 51.45);
}

BOOST_AUTO_TEST_CASE(test_rate_same_at_any_time)
{
    FlatTariff flat(20.0, 0.0);
    BOOST_CHECK_EQUAL(flat.rateAt(UsageReading("2013-01-01", 0, 0.5)), 20.0);
    BOOST_CHECK_EQUAL(flat.rateAt(UsageReading("2013-01-01", 1020, 0.5)), 20.0);
    BOOST_CHECK_EQUAL(flat.rateAt(UsageReading("2013-01-01", 1410, 0.5)), 20.0);
}

BOOST_AUTO_TEST_CASE(test_set_unit_rate)
{
    FlatTariff flat(20.0, 0.0);
    flat.setUnitRate(30.0);
    BOOST_CHECK_EQUAL(flat.getUnitRate(), 30.0);
    BOOST_CHECK_EQUAL(flat.rateAt(UsageReading("2013-01-01", 0, 0.5)), 30.0);
}

// F12 example: 48 x 0.5 kWh at 20p/kWh, 0p standing charge -> £4.80
BOOST_AUTO_TEST_CASE(test_cost_f12_example)
{
    UsageDataSet usage;
    usage.addDay(makeDay("2013-01-01", 48, 0.5));
    FlatTariff flat(20.0, 0.0);
    BOOST_CHECK_SMALL(flat.cost(usage) - 4.80, 0.01);
}

// 2 days x 24 kWh at 20p = 960p, plus 2 x 50p standing = 100p -> £10.60
BOOST_AUTO_TEST_CASE(test_cost_includes_standing_charge)
{
    UsageDataSet usage;
    usage.addDay(makeDay("2013-01-01", 48, 0.5));
    usage.addDay(makeDay("2013-01-02", 48, 0.5));
    FlatTariff flat(20.0, 50.0);
    BOOST_CHECK_SMALL(flat.cost(usage) - 10.60, 0.01);
}

// Incomplete days are not priced (F5): only the complete day is charged
BOOST_AUTO_TEST_CASE(test_cost_ignores_incomplete_days)
{
    UsageDataSet usage;
    usage.addDay(makeDay("2013-01-01", 48, 0.5));
    usage.addDay(makeDay("2013-01-02", 40, 0.5));
    FlatTariff flat(20.0, 50.0);
    BOOST_CHECK_SMALL(flat.cost(usage) - 5.30, 0.01);
}

// F13: (cost / valid days) x 365 -> 2 days costing £10.60 -> £1934.50
BOOST_AUTO_TEST_CASE(test_annual_cost)
{
    UsageDataSet usage;
    usage.addDay(makeDay("2013-01-01", 48, 0.5));
    usage.addDay(makeDay("2013-01-02", 48, 0.5));
    FlatTariff flat(20.0, 50.0);
    BOOST_CHECK_SMALL(flat.annualCost(usage) - 1934.50, 0.01);
}

// D6: no valid days (UsageFileError instead of dividing by zero)
BOOST_AUTO_TEST_CASE(test_annual_cost_no_valid_days)
{
    UsageDataSet empty;
    FlatTariff flat(20.0, 50.0);
    BOOST_CHECK_THROW(flat.annualCost(empty), UsageFileError);
}

// Tests polymorphism called through a Tariff pointer, FlatTariff's rateAt is used
BOOST_AUTO_TEST_CASE(test_polymorphism_through_base_pointer)
{
    UsageDataSet usage;
    usage.addDay(makeDay("2013-01-01", 48, 0.5));
    FlatTariff flat(20.0, 0.0);
    Tariff* tariff = &flat;
    BOOST_CHECK_EQUAL(tariff->rateAt(UsageReading("2013-01-01", 0, 0.5)), 20.0);
    BOOST_CHECK_SMALL(tariff->cost(usage) - 4.80, 0.01);
}

// checks if negative rate is rejected
BOOST_AUTO_TEST_CASE(test_negative_rate_rejected)
{
    BOOST_CHECK_THROW(FlatTariff(-1.0, 50.0), TariffError);
    FlatTariff flat(20.0, 50.0);
    BOOST_CHECK_THROW(flat.setUnitRate(-5.0), TariffError);
    BOOST_CHECK_EQUAL(flat.getUnitRate(), 20.0);
}

// TESTS FOR TARIFF BASE MEMBERS THROUGH FLAT TARIFF//
BOOST_AUTO_TEST_CASE(test_base_setters)
{
    FlatTariff flat(20.0, 50.0);
    flat.setName("My current tariff");
    flat.setStandingCharge(60.0);
    BOOST_CHECK_EQUAL(flat.getName(), "My current tariff");
    BOOST_CHECK_EQUAL(flat.getStandingCharge(), 60.0);
}

BOOST_AUTO_TEST_CASE(test_negative_standing_charge_rejected)
{
    BOOST_CHECK_THROW(FlatTariff(20.0, -1.0), TariffError);
    FlatTariff flat(20.0, 50.0);
    BOOST_CHECK_THROW(flat.setStandingCharge(-5.0), TariffError);
    BOOST_CHECK_EQUAL(flat.getStandingCharge(), 50.0);
}

BOOST_AUTO_TEST_SUITE_END()



// =====================================================================
// UsageDataSet
// =====================================================================
BOOST_AUTO_TEST_SUITE(UsageDataSetTests)

// A new data set is empty
BOOST_AUTO_TEST_CASE(test_empty_data_set)
{
    UsageDataSet data;
    BOOST_CHECK_EQUAL(data.getValidDayCount(), 0);
    BOOST_CHECK_EQUAL(data.getExcludedDayCount(), 0);
    BOOST_CHECK_SMALL(data.getTotalkWh(), 1e-9);
    BOOST_CHECK_EQUAL(data.getDateRange(), "none");
    BOOST_CHECK(data.getCompleteDays().empty());
}

// A complete day is stored and counted as valid
BOOST_AUTO_TEST_CASE(test_add_complete_day)
{
    UsageDataSet data;
    data.addDay(makeDay("2013-01-01", 48, 0.5));   // 24.0 kWh

    BOOST_CHECK_EQUAL(data.getValidDayCount(), 1);
    BOOST_CHECK_EQUAL(data.getExcludedDayCount(), 0);
    BOOST_CHECK_SMALL(data.getTotalkWh() - 24.0, 1e-9);
    BOOST_CHECK_EQUAL(data.getCompleteDays()[0].getDate(), "2013-01-01");
}

// An incomplete day is counted as excluded but not stored (F5)
BOOST_AUTO_TEST_CASE(test_add_incomplete_day)
{
    UsageDataSet data;
    data.addDay(makeDay("2013-01-01", 47, 0.5));

    BOOST_CHECK_EQUAL(data.getValidDayCount(), 0);
    BOOST_CHECK_EQUAL(data.getExcludedDayCount(), 1);
    BOOST_CHECK_SMALL(data.getTotalkWh(), 1e-9);
    BOOST_CHECK_EQUAL(data.getDateRange(), "none");
}

// Totals and date range cover valid days only; excluded days are counted (F5, F6, D2)
BOOST_AUTO_TEST_CASE(test_mixed_days)
{
    UsageDataSet data;
    data.addDay(makeDay("2013-01-01", 48, 0.5));   // valid, 24.0 kWh
    data.addDay(makeDay("2013-01-02", 47, 0.5));   // incomplete
    data.addDay(makeDay("2013-01-03", 48, 0.5));   // valid, 24.0 kWh

    BOOST_CHECK_EQUAL(data.getValidDayCount(), 2);
    BOOST_CHECK_EQUAL(data.getExcludedDayCount(), 1);
    BOOST_CHECK_SMALL(data.getTotalkWh() - 48.0, 1e-9);
    BOOST_CHECK_EQUAL(data.getDateRange(), "2013-01-01 to 2013-01-03");
}

// Date range is first to last valid day, whatever order the days were added in
BOOST_AUTO_TEST_CASE(test_date_range_order)
{
    UsageDataSet data;
    data.addDay(makeDay("2013-01-03", 48, 0.5));
    data.addDay(makeDay("2013-01-01", 48, 0.5));
    data.addDay(makeDay("2013-01-02", 48, 0.5));
    BOOST_CHECK_EQUAL(data.getDateRange(), "2013-01-01 to 2013-01-03");

    UsageDataSet oneDay;
    oneDay.addDay(makeDay("2013-01-01", 48, 0.5));
    BOOST_CHECK_EQUAL(oneDay.getDateRange(), "2013-01-01 to 2013-01-01");
}

// Clock-change days with 46 or 50 readings are valid days
BOOST_AUTO_TEST_CASE(test_clock_change_days_valid)
{
    UsageDataSet data;
    data.addDay(makeDay("2013-03-31", 46, 0.5));   // spring
    data.addDay(makeDay("2013-10-27", 50, 0.5));   // autumn

    BOOST_CHECK_EQUAL(data.getValidDayCount(), 2);
    BOOST_CHECK_EQUAL(data.getExcludedDayCount(), 0);
    BOOST_CHECK_SMALL(data.getTotalkWh() - 48.0, 1e-9);   // (46 + 50) x 0.5
}

BOOST_AUTO_TEST_SUITE_END()


// =====================================================================
// CSVUsageReader
// =====================================================================

// One CSV data row: "YYYY-MM-DD HH:MM,kWh"
static std::string csvRow(const std::string& date, int minute, const std::string& kWh)
{
    std::ostringstream row;
    row << date << ' '
        << std::setw(2) << std::setfill('0') << minute / 60 << ':'
        << std::setw(2) << std::setfill('0') << minute % 60 << ',' << kWh << '\n';
    return row.str();
}

// Rows for the first 'count' half-hours of a day, 0.5 kWh each.
static std::string dayRows(const std::string& date, int count)
{
    std::string rows;
    for (int i = 0; i < count; i++) {
        rows += csvRow(date, i * 30, "0.5");
    }
    return rows;
}

// Writes a test CSV into the working folder and returns its name.
static std::string writeCSV(const std::string& name, const std::string& content)
{
    std::ofstream file(name, std::ios::binary);
    file << content;
    return name;
}

static const std::string HEADER = "timestamp,kwh\n";

BOOST_AUTO_TEST_SUITE(CSVUsageReaderTests)

// A valid file with two complete days loads fully (F1, F6)
BOOST_AUTO_TEST_CASE(test_load_valid_file)
{
    std::string path = writeCSV("test_valid.csv",
        HEADER + dayRows("2013-01-01", 48) + dayRows("2013-01-02", 48));
    CSVUsageReader reader;
    UsageDataSet usage = reader.loadCSV(path);

    BOOST_CHECK_EQUAL(usage.getValidDayCount(), 2);
    BOOST_CHECK_EQUAL(usage.getExcludedDayCount(), 0);
    BOOST_CHECK_SMALL(usage.getTotalkWh() - 48.0, 1e-9);
    BOOST_CHECK_EQUAL(usage.getDateRange(), "2013-01-01 to 2013-01-02");
    BOOST_CHECK(reader.getRejectedRows().empty());
}

// A file that doesn't exist throws UsageFileError (F2)
BOOST_AUTO_TEST_CASE(test_missing_file)
{
    CSVUsageReader reader;
    BOOST_CHECK_THROW(reader.loadCSV("does_not_exist.csv"), UsageFileError);
}

// A wrong header throws UsageFileError, and the message names the file (F2)
BOOST_AUTO_TEST_CASE(test_wrong_header)
{
    std::string path = writeCSV("test_header.csv", "time,energy\n" + dayRows("2013-01-01", 48));
    CSVUsageReader reader;
    BOOST_CHECK_THROW(reader.loadCSV(path), UsageFileError);
    try {
        reader.loadCSV(path);
    } catch (const UsageFileError& e) {
        BOOST_CHECK(std::string(e.what()).find("test_header.csv") != std::string::npos);
    }
}

// A file with no valid rows throws UsageFileError (F2)
BOOST_AUTO_TEST_CASE(test_no_valid_rows)
{
    std::string path = writeCSV("test_no_rows.csv",
        HEADER + "2013-01-01 00:15,0.5\n" + "2013-01-01 01:00,abc\n");
    CSVUsageReader reader;
    BOOST_CHECK_THROW(reader.loadCSV(path), UsageFileError);
}

// A file with valid rows but no complete days throws UsageFileError (F2)
BOOST_AUTO_TEST_CASE(test_no_complete_days)
{
    std::string path = writeCSV("test_no_days.csv", HEADER + dayRows("2013-01-01", 10));
    CSVUsageReader reader;
    BOOST_CHECK_THROW(reader.loadCSV(path), UsageFileError);
}

// Each kind of bad row is skipped and reported with its line number and reason (F3)
BOOST_AUTO_TEST_CASE(test_bad_rows_skipped)
{
    std::string path = writeCSV("test_bad_rows.csv",
        HEADER + dayRows("2013-01-01", 48)      // lines 2-49
        + "2013-01-01 1x:00,0.5\n"             // line 50: timestamp can't be parsed
        + "2013-01-01 10:15,0.5\n"             // line 51: minutes not 00 or 30
        + "2013-01-01 11:00,abc\n"             // line 52: kWh not a number
        + "2013-01-01 12:00,-0.2\n"            // line 53: kWh negative
        + "2013-01-01 00:00,0.5\n");           // line 54: duplicate timestamp
    CSVUsageReader reader;
    UsageDataSet usage = reader.loadCSV(path);
    std::vector<std::string> rejected = reader.getRejectedRows();

    BOOST_CHECK_EQUAL(usage.getValidDayCount(), 1);
    BOOST_CHECK_SMALL(usage.getTotalkWh() - 24.0, 1e-9);
    BOOST_REQUIRE_EQUAL(rejected.size(), 5u);
    BOOST_CHECK(rejected[0].find("Line 50:") == 0);
    BOOST_CHECK(rejected[1].find("Line 51:") == 0);
    BOOST_CHECK(rejected[2].find("Line 52:") == 0);
    BOOST_CHECK(rejected[3].find("Line 53:") == 0);
    BOOST_CHECK(rejected[4].find("Line 54:") == 0);
}

// An incomplete day is left out of pricing and counted (F4, F5)
BOOST_AUTO_TEST_CASE(test_incomplete_day_excluded)
{
    std::string path = writeCSV("test_incomplete.csv",
        HEADER + dayRows("2013-01-01", 48) + dayRows("2013-01-02", 47));
    CSVUsageReader reader;
    UsageDataSet usage = reader.loadCSV(path);

    BOOST_CHECK_EQUAL(usage.getValidDayCount(), 1);
    BOOST_CHECK_EQUAL(usage.getExcludedDayCount(), 1);
    BOOST_CHECK_EQUAL(usage.getDateRange(), "2013-01-01 to 2013-01-01");
}

// Spring clock-change day: no 01:00 or 01:30 rows, 46 readings, complete (F4)
BOOST_AUTO_TEST_CASE(test_spring_clock_change_day)
{
    std::string rows;
    for (int minute = 0; minute < 1440; minute += 30) {
        if (minute != 60 && minute != 90) {
            rows += csvRow("2013-03-31", minute, "0.5");
        }
    }
    std::string path = writeCSV("test_spring.csv", HEADER + rows);
    CSVUsageReader reader;
    UsageDataSet usage = reader.loadCSV(path);

    BOOST_CHECK_EQUAL(usage.getValidDayCount(), 1);
    BOOST_CHECK(reader.getRejectedRows().empty());
}

// Autumn clock-change day: 01:00 and 01:30 twice each, 50 readings, complete (F3, F4)
BOOST_AUTO_TEST_CASE(test_autumn_clock_change_day)
{
    std::string path = writeCSV("test_autumn.csv",
        HEADER + dayRows("2013-10-27", 48)
        + csvRow("2013-10-27", 60, "0.5") + csvRow("2013-10-27", 90, "0.5"));
    CSVUsageReader reader;
    UsageDataSet usage = reader.loadCSV(path);

    BOOST_CHECK_EQUAL(usage.getValidDayCount(), 1);
    BOOST_CHECK(reader.getRejectedRows().empty());
    BOOST_CHECK_SMALL(usage.getTotalkWh() - 25.0, 1e-9);
}

// A third 01:00 on the autumn day is a duplicate (F3)
BOOST_AUTO_TEST_CASE(test_autumn_third_repeat_rejected)
{
    std::string path = writeCSV("test_autumn_third.csv",
        HEADER + dayRows("2013-10-27", 48)
        + csvRow("2013-10-27", 60, "0.5") + csvRow("2013-10-27", 90, "0.5")
        + csvRow("2013-10-27", 60, "0.5"));
    CSVUsageReader reader;
    UsageDataSet usage = reader.loadCSV(path);

    BOOST_CHECK_EQUAL(usage.getValidDayCount(), 1);
    BOOST_CHECK_EQUAL(reader.getRejectedRows().size(), 1u);
}

// A row with an impossible date is skipped (F3)
BOOST_AUTO_TEST_CASE(test_invalid_date_row)
{
    std::string path = writeCSV("test_bad_date.csv",
        HEADER + dayRows("2013-01-01", 48) + "2013-02-30 00:00,0.5\n");
    CSVUsageReader reader;
    UsageDataSet usage = reader.loadCSV(path);

    BOOST_CHECK_EQUAL(usage.getValidDayCount(), 1);
    BOOST_CHECK_EQUAL(reader.getRejectedRows().size(), 1u);
}

// Windows line endings and a blank last line load the same as normal
BOOST_AUTO_TEST_CASE(test_windows_line_endings)
{
    std::string content = HEADER + dayRows("2013-01-01", 48) + "\n";
    std::string windowsContent;
    for (char c : content) {
        windowsContent += (c == '\n') ? std::string("\r\n") : std::string(1, c);
    }
    std::string path = writeCSV("test_crlf.csv", windowsContent);
    CSVUsageReader reader;
    UsageDataSet usage = reader.loadCSV(path);

    BOOST_CHECK_EQUAL(usage.getValidDayCount(), 1);
    BOOST_CHECK(reader.getRejectedRows().empty());
}

// Rejected rows from one load are cleared by the next load
BOOST_AUTO_TEST_CASE(test_rejected_rows_reset)
{
    std::string badPath = writeCSV("test_reset_bad.csv",
        HEADER + dayRows("2013-01-01", 48) + "2013-01-01 10:15,0.5\n");
    std::string goodPath = writeCSV("test_reset_good.csv", HEADER + dayRows("2013-01-01", 48));
    CSVUsageReader reader;

    reader.loadCSV(badPath);
    BOOST_CHECK_EQUAL(reader.getRejectedRows().size(), 1u);
    reader.loadCSV(goodPath);
    BOOST_CHECK(reader.getRejectedRows().empty());
}

BOOST_AUTO_TEST_SUITE_END()



// ---------- TimeBand (F9) ---------- //
BOOST_AUTO_TEST_SUITE(TimeBandTests)

BOOST_AUTO_TEST_CASE(test_constructor_and_getters)
{
    TimeBand peak(TimeWindow(960, 1140), 32.29);
    BOOST_CHECK_EQUAL(peak.getWindow().getStart(), 960);
    BOOST_CHECK_EQUAL(peak.getWindow().getEnd(), 1140);
    BOOST_CHECK_EQUAL(peak.getRate(), 32.29);
}

BOOST_AUTO_TEST_CASE(test_set_rate)
{
    TimeBand band(TimeWindow(0, 420), 10.0);
    band.setRate(12.5);
    BOOST_CHECK_EQUAL(band.getRate(), 12.5);
}

BOOST_AUTO_TEST_CASE(test_negative_rate_rejected)
{
    BOOST_CHECK_THROW(TimeBand(TimeWindow(0, 420), -1.0), TariffError);
    TimeBand band(TimeWindow(0, 420), 10.0);
    BOOST_CHECK_THROW(band.setRate(-1.0), TariffError);
    BOOST_CHECK_EQUAL(band.getRate(), 10.0);
}

// F10: a band time not on the hour/half-hour is rejected by TimeWindow (D8)
BOOST_AUTO_TEST_CASE(test_band_time_off_half_hour)
{
    BOOST_CHECK_THROW(TimeBand(TimeWindow(0, 415), 10.0), InputError);
}

BOOST_AUTO_TEST_SUITE_END()


// ---------- TimeUseTariff (F9, F10) ---------- //
static std::vector<TimeBand> fourBands()
{
    std::vector<TimeBand> bands;
    bands.push_back(TimeBand(TimeWindow(0, 180), 10.0));     // 00:00-03:00
    bands.push_back(TimeBand(TimeWindow(180, 960), 20.0));   // 03:00-16:00
    bands.push_back(TimeBand(TimeWindow(960, 1140), 30.0));  // 16:00-19:00
    bands.push_back(TimeBand(TimeWindow(1140, 1440), 20.0)); // 19:00-24:00
    return bands;
}


BOOST_AUTO_TEST_SUITE(TimeUseTariffTests)
BOOST_AUTO_TEST_CASE(test_constructor_and_getters)
{
    TimeUseTariff tou("Time-of-use", 48.63, fourBands());
    BOOST_CHECK_EQUAL(tou.getName(), "Time-of-use");
    BOOST_CHECK_EQUAL(tou.getStandingCharge(), 48.63);
    BOOST_REQUIRE_EQUAL(tou.getBands().size(), 4u);
    BOOST_CHECK_EQUAL(tou.getBands()[2].getRate(), 30.0);
}

// Start minute is in the band, end minute is in the next band (D7)
BOOST_AUTO_TEST_CASE(test_rate_at_band_boundaries)
{
    TimeUseTariff tou("Time-of-use", 0.0, fourBands());
    BOOST_CHECK_EQUAL(tou.rateAt(UsageReading("2013-01-01", 0, 0.5)), 10.0);
    BOOST_CHECK_EQUAL(tou.rateAt(UsageReading("2013-01-01", 150, 0.5)), 10.0);
    BOOST_CHECK_EQUAL(tou.rateAt(UsageReading("2013-01-01", 180, 0.5)), 20.0);
    BOOST_CHECK_EQUAL(tou.rateAt(UsageReading("2013-01-01", 930, 0.5)), 20.0);
    BOOST_CHECK_EQUAL(tou.rateAt(UsageReading("2013-01-01", 960, 0.5)), 30.0);
    BOOST_CHECK_EQUAL(tou.rateAt(UsageReading("2013-01-01", 1110, 0.5)), 30.0);
    BOOST_CHECK_EQUAL(tou.rateAt(UsageReading("2013-01-01", 1140, 0.5)), 20.0);
    BOOST_CHECK_EQUAL(tou.rateAt(UsageReading("2013-01-01", 1410, 0.5)), 20.0);
}

// 0.5 kWh each half-hour: 6 x 10p + 26 x 20p + 6 x 30p + 10 x 20p = 960 x 0.5 = 480p = £4.80
BOOST_AUTO_TEST_CASE(test_cost_one_day)
{
    UsageDataSet usage;
    usage.addDay(makeDay("2013-01-01", 48, 0.5));
    TimeUseTariff tou("Time-of-use", 0.0, fourBands());
    BOOST_CHECK_SMALL(tou.cost(usage) - 4.80, 0.01);
}

BOOST_AUTO_TEST_CASE(test_bands_in_any_order)
{
    std::vector<TimeBand> bands;
    bands.push_back(TimeBand(TimeWindow(960, 1140), 30.0));
    bands.push_back(TimeBand(TimeWindow(0, 960), 20.0));
    bands.push_back(TimeBand(TimeWindow(1140, 1440), 20.0));
    TimeUseTariff tou("Time-of-use", 0.0, bands);
    BOOST_CHECK_EQUAL(tou.rateAt(UsageReading("2013-01-01", 1020, 0.5)), 30.0);
}

BOOST_AUTO_TEST_CASE(test_single_band_whole_day)
{
    std::vector<TimeBand> bands;
    bands.push_back(TimeBand(TimeWindow(0, 1440), 25.0));
    TimeUseTariff tou("One band", 0.0, bands);
    BOOST_CHECK_EQUAL(tou.rateAt(UsageReading("2013-01-01", 720, 0.5)), 25.0);
}

BOOST_AUTO_TEST_CASE(test_overlapping_bands_rejected)
{
    std::vector<TimeBand> bands;
    bands.push_back(TimeBand(TimeWindow(0, 600), 10.0));
    bands.push_back(TimeBand(TimeWindow(540, 1440), 20.0));
    BOOST_CHECK_THROW(TimeUseTariff("Bad", 0.0, bands), TariffError);
}

BOOST_AUTO_TEST_CASE(test_gap_rejected)
{
    std::vector<TimeBand> bands;
    bands.push_back(TimeBand(TimeWindow(0, 600), 10.0));
    bands.push_back(TimeBand(TimeWindow(660, 1440), 20.0));
    BOOST_CHECK_THROW(TimeUseTariff("Bad", 0.0, bands), TariffError);
}

BOOST_AUTO_TEST_CASE(test_not_whole_day_rejected)
{
    std::vector<TimeBand> bands;
    bands.push_back(TimeBand(TimeWindow(0, 720), 10.0));
    BOOST_CHECK_THROW(TimeUseTariff("Bad", 0.0, bands), TariffError);
}

BOOST_AUTO_TEST_CASE(test_band_count_limits)
{
    std::vector<TimeBand> none;
    BOOST_CHECK_THROW(TimeUseTariff("Bad", 0.0, none), TariffError);

    std::vector<TimeBand> five = fourBands();
    five.pop_back();
    five.push_back(TimeBand(TimeWindow(1140, 1290), 20.0));
    five.push_back(TimeBand(TimeWindow(1290, 1440), 20.0));
    BOOST_CHECK_THROW(TimeUseTariff("Bad", 0.0, five), TariffError);
}

// Polymorphism: same Tariff* interface, ToU pricing
BOOST_AUTO_TEST_CASE(test_polymorphism_through_base_pointer)
{
    TimeUseTariff tou("Time-of-use", 0.0, fourBands());
    Tariff* tariff = &tou;
    BOOST_CHECK_EQUAL(tariff->rateAt(UsageReading("2013-01-01", 1020, 0.5)), 30.0);
}

BOOST_AUTO_TEST_SUITE_END()



// ---------- EconomyTariff (F8) ---------- //
BOOST_AUTO_TEST_SUITE(EconomyTariffTests)

BOOST_AUTO_TEST_CASE(test_constructor_and_getters)
{
    EconomyTariff e7(31.11, 14.31, 51.02, TimeWindow(0, 420));
    BOOST_CHECK_EQUAL(e7.getName(), "Economy 7");
    BOOST_CHECK_EQUAL(e7.getDayRate(), 31.11);
    BOOST_CHECK_EQUAL(e7.getNightRate(), 14.31);
    BOOST_CHECK_EQUAL(e7.getStandingCharge(), 51.02);
    BOOST_CHECK_EQUAL(e7.getNightWindow().getStart(), 0);
    BOOST_CHECK_EQUAL(e7.getNightWindow().getEnd(), 420);
}

// Inherits from TimeUseTariff: 00:00-07:00 night + 07:00-24:00 day = 2 bands
BOOST_AUTO_TEST_CASE(test_builds_time_use_bands)
{
    EconomyTariff e7(20.0, 10.0, 0.0, TimeWindow(0, 420));
    BOOST_CHECK_EQUAL(e7.getBands().size(), 2u);
    EconomyTariff shifted(20.0, 10.0, 0.0, TimeWindow(30, 450));
    BOOST_CHECK_EQUAL(shifted.getBands().size(), 3u);
}

BOOST_AUTO_TEST_CASE(test_rate_at_night_and_day)
{
    EconomyTariff e7(20.0, 10.0, 0.0, TimeWindow(0, 420));
    BOOST_CHECK_EQUAL(e7.rateAt(UsageReading("2013-01-01", 0, 0.5)), 10.0);
    BOOST_CHECK_EQUAL(e7.rateAt(UsageReading("2013-01-01", 390, 0.5)), 10.0);
    BOOST_CHECK_EQUAL(e7.rateAt(UsageReading("2013-01-01", 420, 0.5)), 20.0);
    BOOST_CHECK_EQUAL(e7.rateAt(UsageReading("2013-01-01", 1410, 0.5)), 20.0);
}

// F8: the night window can be any 7 hours within the day, e.g. 00:30-07:30
BOOST_AUTO_TEST_CASE(test_shifted_night_window)
{
    EconomyTariff e7(20.0, 10.0, 0.0, TimeWindow(30, 450));
    BOOST_CHECK_EQUAL(e7.rateAt(UsageReading("2013-01-01", 0, 0.5)), 20.0);
    BOOST_CHECK_EQUAL(e7.rateAt(UsageReading("2013-01-01", 30, 0.5)), 10.0);
    BOOST_CHECK_EQUAL(e7.rateAt(UsageReading("2013-01-01", 420, 0.5)), 10.0);
    BOOST_CHECK_EQUAL(e7.rateAt(UsageReading("2013-01-01", 450, 0.5)), 20.0);
}

// 14 night readings x 0.5 kWh x 10p = 70p; 34 day readings x 0.5 kWh x 20p = 340p -> £4.10
BOOST_AUTO_TEST_CASE(test_cost_one_day)
{
    UsageDataSet usage;
    usage.addDay(makeDay("2013-01-01", 48, 0.5));
    EconomyTariff e7(20.0, 10.0, 0.0, TimeWindow(0, 420));
    BOOST_CHECK_SMALL(e7.cost(usage) - 4.10, 0.01);
}

BOOST_AUTO_TEST_CASE(test_night_window_not_seven_hours)
{
    BOOST_CHECK_THROW(EconomyTariff(20.0, 10.0, 0.0, TimeWindow(0, 360)), TariffError);
    BOOST_CHECK_THROW(EconomyTariff(20.0, 10.0, 0.0, TimeWindow(0, 480)), TariffError);
}

BOOST_AUTO_TEST_CASE(test_negative_rates_rejected)
{
    BOOST_CHECK_THROW(EconomyTariff(-1.0, 10.0, 0.0, TimeWindow(0, 420)), TariffError);
    BOOST_CHECK_THROW(EconomyTariff(20.0, -1.0, 0.0, TimeWindow(0, 420)), TariffError);
}

// Setters rebuild the bands (through the protected setBands), so prices follow the new values
BOOST_AUTO_TEST_CASE(test_setters_update_pricing)
{
    EconomyTariff e7(20.0, 10.0, 0.0, TimeWindow(0, 420));
    e7.setDayRate(25.0);
    e7.setNightRate(12.0);
    BOOST_CHECK_EQUAL(e7.getDayRate(), 25.0);
    BOOST_CHECK_EQUAL(e7.getNightRate(), 12.0);
    BOOST_CHECK_EQUAL(e7.rateAt(UsageReading("2013-01-01", 600, 0.5)), 25.0);
    BOOST_CHECK_EQUAL(e7.rateAt(UsageReading("2013-01-01", 60, 0.5)), 12.0);

    e7.setNightWindow(TimeWindow(60, 480));
    BOOST_CHECK_EQUAL(e7.getNightWindow().getStart(), 60);
    BOOST_CHECK_EQUAL(e7.rateAt(UsageReading("2013-01-01", 30, 0.5)), 25.0);
    BOOST_CHECK_EQUAL(e7.rateAt(UsageReading("2013-01-01", 450, 0.5)), 12.0);
}

// A rejected setter value leaves the tariff exactly as it was
BOOST_AUTO_TEST_CASE(test_invalid_setters_leave_tariff_unchanged)
{
    EconomyTariff e7(20.0, 10.0, 0.0, TimeWindow(0, 420));
    BOOST_CHECK_THROW(e7.setDayRate(-5.0), TariffError);
    BOOST_CHECK_THROW(e7.setNightWindow(TimeWindow(0, 300)), TariffError);
    BOOST_CHECK_EQUAL(e7.getDayRate(), 20.0);
    BOOST_CHECK_EQUAL(e7.getNightWindow().getEnd(), 420);
    BOOST_CHECK_EQUAL(e7.rateAt(UsageReading("2013-01-01", 600, 0.5)), 20.0);
}

// 3 levels of inheritance
BOOST_AUTO_TEST_CASE(test_polymorphism_through_base_pointers)
{
    EconomyTariff e7(20.0, 10.0, 0.0, TimeWindow(0, 420));
    TimeUseTariff* asTimeUse = &e7;
    Tariff* asTariff = &e7;
    BOOST_CHECK_EQUAL(asTimeUse->rateAt(UsageReading("2013-01-01", 0, 0.5)), 10.0);
    BOOST_CHECK_EQUAL(asTariff->rateAt(UsageReading("2013-01-01", 600, 0.5)), 20.0);
}

BOOST_AUTO_TEST_SUITE_END()



// ---------- TariffResult (F15, F18) ---------- //
BOOST_AUTO_TEST_SUITE(TariffResultTests)

BOOST_AUTO_TEST_CASE(test_constructor_and_getters)
{
    TariffResult result("Economy 7", 4.10, 1496.50, 255.50);
    BOOST_CHECK_EQUAL(result.getTariffName(), "Economy 7");
    BOOST_CHECK_EQUAL(result.getTotalCost(), 4.10);
    BOOST_CHECK_EQUAL(result.getAnnualCost(), 1496.50);
    BOOST_CHECK_EQUAL(result.getSavings(), 255.50);
}

// F15: a tariff dearer than the current one has a negative saving
BOOST_AUTO_TEST_CASE(test_negative_saving)
{
    TariffResult result("Flat 30p", 7.20, 2628.00, -876.00);
    BOOST_CHECK_EQUAL(result.getSavings(), -876.00);
}

BOOST_AUTO_TEST_SUITE_END()


// ---------- TariffComparison (F14, F15, D1, D6) ---------- //
static UsageDataSet oneDayUsage()
{
    UsageDataSet usage;
    usage.addDay(makeDay("2013-01-01", 48, 0.5));
    return usage;
}

BOOST_AUTO_TEST_SUITE(TariffComparisonTests)

BOOST_AUTO_TEST_CASE(test_empty_comparison)
{
    TariffComparison comparison;
    BOOST_CHECK(comparison.listTariffs().empty());
    BOOST_CHECK(comparison.rank(oneDayUsage()).empty());
}

BOOST_AUTO_TEST_CASE(test_add_and_list_in_order)
{
    FlatTariff flat(20.0, 0.0);
    EconomyTariff e7(20.0, 10.0, 0.0, TimeWindow(0, 420));
    TariffComparison comparison;
    comparison.addTariff(&flat);
    comparison.addTariff(&e7);
    std::vector<Tariff*> listed = comparison.listTariffs();
    BOOST_REQUIRE_EQUAL(listed.size(), 2u);
    BOOST_CHECK(listed[0] == &flat);
    BOOST_CHECK(listed[1] == &e7);
}

// One day of 48 x 0.5 kWh: E7 £4.10, Flat 20p £4.80, Flat 30p £7.20 per day; annual = x 365
BOOST_AUTO_TEST_CASE(test_rank_cheapest_first_with_savings)
{
    FlatTariff flat20(20.0, 0.0);
    flat20.setName("Flat 20p");
    EconomyTariff e7(20.0, 10.0, 0.0, TimeWindow(0, 420));
    FlatTariff flat30(30.0, 0.0);
    flat30.setName("Flat 30p");

    TariffComparison comparison;
    comparison.addTariff(&flat20);
    comparison.addTariff(&e7);
    comparison.addTariff(&flat30);
    comparison.setCurrentTariff(0);

    std::vector<TariffResult> results = comparison.rank(oneDayUsage());
    BOOST_REQUIRE_EQUAL(results.size(), 3u);
    BOOST_CHECK_EQUAL(results[0].getTariffName(), "Economy 7");
    BOOST_CHECK_SMALL(results[0].getTotalCost() - 4.10, 0.01);
    BOOST_CHECK_SMALL(results[0].getAnnualCost() - 1496.50, 0.01);
    BOOST_CHECK_SMALL(results[0].getSavings() - 255.50, 0.01);
    BOOST_CHECK_EQUAL(results[1].getTariffName(), "Flat 20p");
    BOOST_CHECK_SMALL(results[1].getAnnualCost() - 1752.00, 0.01);
    BOOST_CHECK_SMALL(results[1].getSavings(), 0.01);
    BOOST_CHECK_EQUAL(results[2].getTariffName(), "Flat 30p");
    BOOST_CHECK_SMALL(results[2].getAnnualCost() - 2628.00, 0.01);
    BOOST_CHECK_SMALL(results[2].getSavings() + 876.00, 0.01);
}

// F14: equal costs keep the order they were entered in
BOOST_AUTO_TEST_CASE(test_equal_costs_keep_entry_order)
{
    FlatTariff first(20.0, 0.0);
    first.setName("First");
    FlatTariff second(20.0, 0.0);
    second.setName("Second");
    FlatTariff cheapest(10.0, 0.0);
    cheapest.setName("Cheapest");

    TariffComparison comparison;
    comparison.addTariff(&first);
    comparison.addTariff(&second);
    comparison.addTariff(&cheapest);

    std::vector<TariffResult> results = comparison.rank(oneDayUsage());
    BOOST_REQUIRE_EQUAL(results.size(), 3u);
    BOOST_CHECK_EQUAL(results[0].getTariffName(), "Cheapest");
    BOOST_CHECK_EQUAL(results[1].getTariffName(), "First");
    BOOST_CHECK_EQUAL(results[2].getTariffName(), "Second");
}

// F15: savings are measured against whichever tariff is current
BOOST_AUTO_TEST_CASE(test_current_tariff_changes_savings)
{
    FlatTariff flat20(20.0, 0.0);
    EconomyTariff e7(20.0, 10.0, 0.0, TimeWindow(0, 420));
    TariffComparison comparison;
    comparison.addTariff(&flat20);
    comparison.addTariff(&e7);
    comparison.setCurrentTariff(1);

    std::vector<TariffResult> results = comparison.rank(oneDayUsage());
    BOOST_REQUIRE_EQUAL(results.size(), 2u);
    BOOST_CHECK_SMALL(results[0].getSavings(), 0.01);
    BOOST_CHECK_SMALL(results[1].getSavings() + 255.50, 0.01);
}

BOOST_AUTO_TEST_CASE(test_invalid_current_tariff_rejected)
{
    TariffComparison comparison;
    BOOST_CHECK_THROW(comparison.setCurrentTariff(0), InputError);
    FlatTariff flat(20.0, 0.0);
    comparison.addTariff(&flat);
    BOOST_CHECK_THROW(comparison.setCurrentTariff(1), InputError);
    BOOST_CHECK_THROW(comparison.setCurrentTariff(-1), InputError);
}

BOOST_AUTO_TEST_CASE(test_null_tariff_rejected)
{
    TariffComparison comparison;
    BOOST_CHECK_THROW(comparison.addTariff(nullptr), InputError);
    BOOST_CHECK(comparison.listTariffs().empty());
}

// D6: nothing to price - UsageFileError, not a £0 ranking
BOOST_AUTO_TEST_CASE(test_rank_no_valid_days)
{
    FlatTariff flat(20.0, 0.0);
    TariffComparison comparison;
    comparison.addTariff(&flat);
    UsageDataSet empty;
    BOOST_CHECK_THROW(comparison.rank(empty), UsageFileError);
}

BOOST_AUTO_TEST_SUITE_END()


// ---------- LoadShiftScenario (F16, F17, F18) ---------- //
// Test day: 0.5 kWh every half-hour; peak 16:00-19:00 holds 3 kWh, off-peak 00:00-07:00 holds 7 kWh
BOOST_AUTO_TEST_SUITE(LoadShiftScenarioTests)

BOOST_AUTO_TEST_CASE(test_constructor_and_getters)
{
    LoadShiftScenario scenario(2.0, TimeWindow(960, 1140), TimeWindow(0, 420));
    BOOST_CHECK_EQUAL(scenario.getDailyShiftKWh(), 2.0);
    BOOST_CHECK_EQUAL(scenario.getPeakWindow().getStart(), 960);
    BOOST_CHECK_EQUAL(scenario.getOffPeakWindow().getEnd(), 420);
}

BOOST_AUTO_TEST_CASE(test_apply_moves_x)
{
    LoadShiftScenario scenario(2.0, TimeWindow(960, 1140), TimeWindow(0, 420));
    UsageDataSet shifted = scenario.apply(oneDayUsage());
    BOOST_REQUIRE_EQUAL(shifted.getValidDayCount(), 1);
    DailyUsage day = shifted.getCompleteDays()[0];
    BOOST_CHECK_SMALL(kWhInWindow(day, TimeWindow(960, 1140)) - 1.0, 1e-9);
    BOOST_CHECK_SMALL(kWhInWindow(day, TimeWindow(0, 420)) - 9.0, 1e-9);
    BOOST_CHECK_SMALL(shifted.getTotalkWh() - 24.0, 1e-9);
}

// F16: X = 5 but only 3 kWh of peak usage -> 3 kWh moves
BOOST_AUTO_TEST_CASE(test_apply_capped_at_peak_usage)
{
    LoadShiftScenario scenario(5.0, TimeWindow(960, 1140), TimeWindow(0, 420));
    DailyUsage day = scenario.apply(oneDayUsage()).getCompleteDays()[0];
    BOOST_CHECK_SMALL(kWhInWindow(day, TimeWindow(960, 1140)), 1e-9);
    BOOST_CHECK_SMALL(kWhInWindow(day, TimeWindow(0, 420)) - 10.0, 1e-9);
}

// F18 needs the "before" data: apply must not change the original usage
BOOST_AUTO_TEST_CASE(test_original_usage_unchanged)
{
    UsageDataSet usage = oneDayUsage();
    LoadShiftScenario scenario(2.0, TimeWindow(960, 1140), TimeWindow(0, 420));
    scenario.apply(usage);
    DailyUsage original = usage.getCompleteDays()[0];
    BOOST_CHECK_SMALL(kWhInWindow(original, TimeWindow(960, 1140)) - 3.0, 1e-9);
}

// F18: E7 before 410p; after 9 kWh x 10p + 15 kWh x 20p = 390p. Flat is unchanged at 480p
BOOST_AUTO_TEST_CASE(test_reprice_after_shift)
{
    UsageDataSet usage = oneDayUsage();
    LoadShiftScenario scenario(2.0, TimeWindow(960, 1140), TimeWindow(0, 420));
    UsageDataSet shifted = scenario.apply(usage);
    EconomyTariff e7(20.0, 10.0, 0.0, TimeWindow(0, 420));
    FlatTariff flat(20.0, 0.0);
    BOOST_CHECK_SMALL(e7.cost(usage) - 4.10, 0.01);
    BOOST_CHECK_SMALL(e7.cost(shifted) - 3.90, 0.01);
    BOOST_CHECK_SMALL(flat.cost(usage) - 4.80, 0.01);
    BOOST_CHECK_SMALL(flat.cost(shifted) - 4.80, 0.01);
}

// F17: negative X or overlapping windows are rejected
BOOST_AUTO_TEST_CASE(test_invalid_input_rejected)
{
    BOOST_CHECK_THROW(LoadShiftScenario(-1.0, TimeWindow(960, 1140), TimeWindow(0, 420)), InputError);
    BOOST_CHECK_THROW(LoadShiftScenario(2.0, TimeWindow(960, 1140), TimeWindow(1080, 1260)), InputError);
}

BOOST_AUTO_TEST_CASE(test_setters)
{
    LoadShiftScenario scenario(2.0, TimeWindow(960, 1140), TimeWindow(0, 420));
    scenario.setDailyShiftKWh(3.0);
    scenario.setWindows(TimeWindow(1020, 1200), TimeWindow(60, 480));
    BOOST_CHECK_EQUAL(scenario.getDailyShiftKWh(), 3.0);
    BOOST_CHECK_EQUAL(scenario.getPeakWindow().getStart(), 1020);

    BOOST_CHECK_THROW(scenario.setDailyShiftKWh(-1.0), InputError);
    BOOST_CHECK_THROW(scenario.setWindows(TimeWindow(0, 600), TimeWindow(300, 900)), InputError);
    BOOST_CHECK_EQUAL(scenario.getDailyShiftKWh(), 3.0);
    BOOST_CHECK_EQUAL(scenario.getPeakWindow().getStart(), 1020);
}

BOOST_AUTO_TEST_SUITE_END()

/*
// ---------- Demo program ----------
// To run: comment out the BOOST_TEST_MODULE define and the Boost #include at the top,
// Run group09_project_EE2010.
int main() {
    SystemUI ui;
    try {
        ui.displayMenu();                                   // N8 credit

        CSVUsageReader reader;
        UsageDataSet usage = reader.loadCSV(ui.requestCSVFile());   // F1, F2
        ui.displayLoadSummary(usage, reader.getRejectedRows());     // F3, F5, F6

        // D1: tariffs live at the top level of main; the comparison only points to them
        FlatTariff flat = ui.requestFlatTariff();           // F7, F11
        EconomyTariff economy = ui.requestEconomyTariff();  // F8, F11
        TimeUseTariff timeUse = ui.requestTimeUseTariff();  // F9, F10, F11

        TariffComparison comparison;
        comparison.addTariff(&flat);
        comparison.addTariff(&economy);
        comparison.addTariff(&timeUse);
        comparison.setCurrentTariff(ui.requestCurrentTariff(comparison.listTariffs()));   // F15

        ui.displayResults("Before load shift", comparison.rank(usage),
                          usage.getValidDayCount());        // F12-F15

        LoadShiftScenario scenario = ui.requestLoadShiftDetails();   // F16, F17
        UsageDataSet shifted = scenario.apply(usage);
        ui.displayResults("After load shift", comparison.rank(shifted),
                          shifted.getValidDayCount());      // F18
    } catch (const std::runtime_error& e) {
        ui.displayError(e.what());                          // N4
        return 1;
    }
    return 0;
}
*/