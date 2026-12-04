#include "CSVUsageReader.h"
#include "Exceptions.h"
#include <cctype>
#include <cmath>
#include <fstream>
#include <map>
#include <stdexcept>

// Removes a trailing carriage return, so files saved with Windows line endings load the same way..
// A carriage return is an invisible character at the end of a line of text (r in C++.)
static std::string removeCarriageReturn(const std::string& line) {
    if (!line.empty() && line.back() == '\r') {
        return line.substr(0, line.size() - 1);
    }
    return line;
}

// True if the text is not empty and every character is a digit 0-9.
static bool isAllDigits(const std::string& text) {
    if (text.empty()) {
        return false;
    }
    for (char c : text) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    return true;
}

// Returns the day for a date, creating it if it isn't yet.
// Throws InputError if the date is not a valid calendar date.
static DailyUsage& findOrAddDay(std::map<std::string, DailyUsage>& days, const std::string& date) {
    auto day = days.find(date);
    if (day == days.end()) {
        day = days.emplace(date, DailyUsage(date)).first;
    }
    return day->second;
}

UsageDataSet CSVUsageReader::loadCSV(const std::string& path)
{
    filename = path;
    rejectedRows.clear();

    std::ifstream file(filename);
    if (!file.is_open()) {
        throw UsageFileError("Cannot open usage file: " + filename);
    }

    // The header must be exactly "timestamp,kwh".
    std::string header;
    std::getline(file, header);
    header = removeCarriageReturn(header);
    const std::string byteOrderMark = "\xEF\xBB\xBF";
    if (header.compare(0, byteOrderMark.size(), byteOrderMark) == 0) {
        header = header.substr(byteOrderMark.size());
    }
    if (header != "timestamp,kwh") {
        throw UsageFileError("Usage file " + filename + " does not start with the header row timestamp,kwh");
    }

    std::vector<UsageReading> accepted;
    std::map<std::string, DailyUsage> checkedDays;   // rejects invalid dates and duplicate timestamps
    std::string line;
    int lineNumber = 1;

    while (std::getline(file, line)) {
        lineNumber++;
        line = removeCarriageReturn(line);
        if (line.empty()) {
            continue;   // blank lines, e.g. at the end of the file
        }
        try {
            UsageReading reading = parseRow(line, lineNumber);
            findOrAddDay(checkedDays, reading.getDate()).addReading(reading);
            accepted.push_back(reading);
        } catch (const RowFormatError& e) {
            rejectedRows.push_back("Line " + std::to_string(e.getLineNumber()) + ": " + e.what());
        } catch (const InputError& e) {
            rejectedRows.push_back("Line " + std::to_string(lineNumber) + ": " + e.what());
        }
    }

    if (accepted.empty()) {
        throw UsageFileError("Usage file " + filename + " contains no valid rows");
    }
    UsageDataSet usage = groupReading(accepted);
    if (usage.getValidDayCount() == 0) {
        throw UsageFileError("Usage file " + filename + " contains no complete days");
    }
    return usage;
}

UsageReading CSVUsageReader::parseRow(const std::string& line, int lineNumber) const
{
    std::size_t comma = line.find(',');
    if (comma == std::string::npos || line.find(',', comma + 1) != std::string::npos) {
        throw RowFormatError(lineNumber, "expected two values: timestamp,kwh");
    }
    std::string timestamp = line.substr(0, comma);
    std::string kWhText = line.substr(comma + 1);

    // Timestamp "YYYY-MM-DD HH:MM"; the date itself is checked when the reading is added to its day
    if (timestamp.size() != 16 || timestamp[10] != ' ' || timestamp[13] != ':'
        || !isAllDigits(timestamp.substr(11, 2)) || !isAllDigits(timestamp.substr(14, 2))) {
        throw RowFormatError(lineNumber, "timestamp can't be parsed: " + timestamp);
    }
    std::string date = timestamp.substr(0, 10);
    int hours = std::stoi(timestamp.substr(11, 2));
    int minutes = std::stoi(timestamp.substr(14, 2));
    if (hours > 23 || minutes > 59) {
        throw RowFormatError(lineNumber, "timestamp can't be parsed: " + timestamp);
    }
    if (minutes != 0 && minutes != 30) {
        throw RowFormatError(lineNumber, "minutes must be 00 or 30: " + timestamp);
    }

    // kWh: the whole value must be a finite number
    double kWh = 0.0;
    std::size_t charactersUsed = 0;
    try {
        kWh = std::stod(kWhText, &charactersUsed);
    } catch (const std::logic_error&) {
        charactersUsed = 0;
    }
    if (kWhText.empty() || charactersUsed != kWhText.size() || !std::isfinite(kWh)) {
        throw RowFormatError(lineNumber, "kWh is not a number: " + kWhText);
    }
    if (kWh < 0) {
        throw RowFormatError(lineNumber, "kWh is negative: " + kWhText);
    }

    return UsageReading(date, hours * 60 + minutes, kWh);
}

UsageDataSet CSVUsageReader::groupReading(const std::vector<UsageReading>& readings) const
{
    std::map<std::string, DailyUsage> days;   // a map keeps the days in date order
    for (const UsageReading& r : readings) {
        findOrAddDay(days, r.getDate()).addReading(r);
    }

    UsageDataSet usage;
    for (const auto& entry : days) {
        usage.addDay(entry.second);
    }
    return usage;
}

std::vector<std::string> CSVUsageReader::getRejectedRows() const {
    return rejectedRows;
}