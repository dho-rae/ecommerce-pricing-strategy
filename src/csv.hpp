#ifndef CSV_HPP
#define CSV_HPP

#include <istream>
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

// A CSV file read into memory. Columns are found by their header name, so
// they can appear in any order and optional columns can be left out.
class CsvTable {
public:
    struct Row {
        int lineNumber;
        std::vector<std::string> fields;
    };

    // Reads the header row and every non-empty data row.
    bool read(std::istream& in, const std::string& source, std::string& error);

    // Index of a column, or -1 if the header doesn't have it.
    int column(const std::string& name) const;

    // Fills `error` naming any of `names` missing from the header.
    bool requireColumns(const std::vector<std::string>& names, std::string& error) const;

    // Text of a column in a row ("" if the column or field is missing).
    std::string text(const Row& row, int columnIndex) const;

    // Reads a number from a column. A missing optional column or an empty
    // optional field gives `fallback`. Values outside [low, high] are rejected.
    bool number(const Row& row, const std::string& name, double low, double high,
                double& value, std::string& error, bool optional = false,
                double fallback = 0.0) const;

    const std::vector<Row>& rows() const { return rows_; }

private:
    std::string source_;
    std::vector<std::string> header_;
    std::vector<Row> rows_;
};

#endif
