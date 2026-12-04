#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdexcept>
#include <string>

// All program errors derive from std::runtime_error, so main can catch them in one place and report them without crashing (N4).

// Thrown when a usage file can't be used at all: missing file, wrong
// header row, no valid rows or no complete days (F2), or nothing to price (D6).
class UsageFileError : public std::runtime_error {
public:
    UsageFileError(const std::string& message)
        : std::runtime_error(message) {}
};

// Thrown for one bad row in the CSV (F3). Stores the line number so the loader can report it and carry on with the next row.
class RowFormatError : public std::runtime_error {
private:
    int lineNumber;   // line in the CSV file where the fault was found

public:
    RowFormatError(int lineNumber, const std::string& reason)
        : std::runtime_error(reason), lineNumber(lineNumber) {}

    int getLineNumber() const { return lineNumber; }
};

// Thrown when a tariff is invalid, e.g. bands that overlap,    leave gaps or exceed 4 bands (F9, F10).
class TariffError : public std::runtime_error {
public:
    TariffError(const std::string& message)
        : std::runtime_error(message) {}
};

// Thrown for invalid user input, e.g. a negative shift amount (F17) or a time window that isn't on the half-hour (D8).
class InputError : public std::runtime_error {
public:
    InputError(const std::string& message)
        : std::runtime_error(message) {}
};

#endif // EXCEPTIONS_H