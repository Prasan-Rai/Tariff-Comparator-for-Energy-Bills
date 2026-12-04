#ifndef CSVUSAGEREADER_H
#define CSVUSAGEREADER_H

#include <string>
#include <vector>
#include "UsageReading.h"
#include "UsageDataSet.h"

// Loads a usage CSV in the format of SRS Section 3.1 (header "timestamp,kwh", rows "YYYY-MM-DD HH:MM,kWh" in UK local time) into a UsageDataSet (F1).
// Bad rows are skipped and recorded with their line number and reason (F3).
class CSVUsageReader {
private:
    std::string filename;                   // file most recently loaded
    std::vector<std::string> rejectedRows;  // "Line N: reason" for each skipped row (F3)

    // Converts one data row into a reading. Throws RowFormatError if the timestamp
    // can't be parsed, the minutes aren't 00 or 30, or the kWh is not a number
    // or is negative (F3).
    UsageReading parseRow(const std::string& line, int lineNumber) const;

    // Groups readings into calendar days: complete days are kept and
    // incomplete days are counted (F4, F5).
    UsageDataSet groupReading(const std::vector<UsageReading>& readings) const;

public:
    // Throws UsageFileError naming the file if it can't be opened, doesn't start
    // with the header row, or has no valid rows or no complete days (F2).
    UsageDataSet loadCSV(const std::string& path);

    std::vector<std::string> getRejectedRows() const;
};

#endif // CSVUSAGEREADER_H