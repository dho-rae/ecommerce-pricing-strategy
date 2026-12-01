#ifndef CSV_HPP
#define CSV_HPP

#include <string>
#include <vector>

// Splits one line of a simple CSV file on commas.
// Quoted fields are not supported, so names must not contain commas.
std::vector<std::string> splitCsvLine(const std::string& line);

// Parses `field` as a number. Returns false if it isn't one, leaving `value`
// unchanged. Error handling uses return values rather than exceptions so the
// same code builds for the browser (WebAssembly) as well as the desktop.
bool parseNumber(const std::string& field, double& value);

// Builds an error message such as "prices.csv, line 3: 'abc' is not a valid retail_price".
std::string fieldError(const std::string& source, int lineNumber,
                       const std::string& field, const std::string& column);

#endif
