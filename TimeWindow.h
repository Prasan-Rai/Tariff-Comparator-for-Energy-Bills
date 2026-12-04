#ifndef TIMEWINDOW_H
#define TIMEWINDOW_H

// A time-of-day window, stored as minutes since midnight.
// Used for tariff time bands, the Economy 7 night window and the load-shift peak/off-peak windows.
// Example: 00:00-07:00 is TimeWindow(0, 420); 19:00-24:00 is TimeWindow(1140, 1440).
// Eg1, numbers in brackets represents time interval in minutes from midnight(00:00)
// The start minute is inside the window; the end minute is not.
// Rules (checked by the constructor, throws InputError):
//   - start and end are on the hour or half-hour (multiples of 30)
//   - 0 <= start < end <= 1440 (windows do not cross midnight)
class TimeWindow {
private:
    int startMinute;   // start of the window, minutes since midnight
    int endMinute;     // end of the window, minutes since midnight

public:
    // Creates a window from start to end (minutes since midnight).
    TimeWindow(int start, int end);

    int getStart() const;
    int getEnd() const;

    // True if the given minute of the day falls inside this window.
    bool contains(int minute) const;

    // True if this window and the other share any minute.
    bool overlap(const TimeWindow& other) const;

    // Length of the window in minutes.
    int lengthMinute() const;
};

#endif // TIMEWINDOW_H