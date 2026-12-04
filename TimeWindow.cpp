#include "TimeWindow.h"
#include "Exceptions.h"

// Creates a window and checks it is valid (D7, D8).
// Throws InputError if a time is not on the hour or half-hour, is outside 00:00-24:00, or if the start is not before the end.
TimeWindow::TimeWindow(int start, int end)
    : startMinute(start), endMinute(end)
{
    if (start % 30 != 0 || end % 30 != 0) {
        throw InputError("Time window must start and end on the hour or half-hour");
    }
    if (start < 0 || end > 1440) {
        throw InputError("Time window must be between 00:00 and 24:00");
    }
    if (start >= end) {
        throw InputError("Time window start must be before its end (windows cannot cross midnight)");
    }
}

int TimeWindow::getStart() const {
    return startMinute;
}

int TimeWindow::getEnd() const {
    return endMinute;
}

// Start is inside the window, end is not: [start, end]
bool TimeWindow::contains(int minute) const {
    return minute >= startMinute && minute < endMinute;
}

// Two windows overlap if each one starts before the other one ends.
// Windows that only touch (e.g. 00:00-07:00 and 07:00-09:00) do not overlap.
bool TimeWindow::overlap(const TimeWindow& other) const {
    return startMinute < other.endMinute && other.startMinute < endMinute;
}

int TimeWindow::lengthMinute() const {
    return endMinute - startMinute;
}