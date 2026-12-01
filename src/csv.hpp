#ifndef CSV_HPP
#define CSV_HPP

#include <string>
#include <vector>

// Splits one line of a simple CSV file on commas.
// Quoted fields are not supported, so names must not contain commas.
std::vector<std::string> splitCsvLine(const std::string& line);

// Converts a field to a number and throws std::runtime_error naming the
// file, line and column if it is not a valid number.
double parseNumber(const std::string& field, const std::string& file,
                   int lineNumber, const std::string& column);

#endif
