#include "csv.hpp"

#include <cerrno>
#include <cstdlib>

std::vector<std::string> splitCsvLine(const std::string& line) {
    std::string text = line;
    if (!text.empty() && text.back() == '\r') {
        text.pop_back();  // tolerate Windows line endings
    }
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        std::size_t comma = text.find(',', start);
        if (comma == std::string::npos) {
            fields.push_back(text.substr(start));  // keeps a trailing empty field
            return fields;
        }
        fields.push_back(text.substr(start, comma - start));
        start = comma + 1;
    }
}

bool parseNumber(const std::string& field, double& value) {
    if (field.empty()) {
        return false;
    }
    const char* start = field.c_str();
    char* end = nullptr;
    errno = 0;
    double parsed = std::strtod(start, &end);
    if (end != start + field.size() || errno == ERANGE) {
        return false;  // not a number, trailing characters, or out of range
    }
    value = parsed;
    return true;
}

std::string fieldError(const std::string& source, int lineNumber,
                       const std::string& field, const std::string& column) {
    return source + ", line " + std::to_string(lineNumber) + ": '" + field +
           "' is not a valid " + column;
}

bool CsvTable::read(std::istream& in, const std::string& source, std::string& error) {
    source_ = source;
    header_.clear();
    rows_.clear();
    std::string line;
    if (!std::getline(in, line)) {
        error = source + " is empty: it needs a header row";
        return false;
    }
    for (std::string name : splitCsvLine(line)) {
        // Trim spaces so " retail_price" still matches.
        std::size_t first = name.find_first_not_of(' ');
        std::size_t last = name.find_last_not_of(' ');
        header_.push_back(first == std::string::npos ? "" : name.substr(first, last - first + 1));
    }
    int lineNumber = 1;
    while (std::getline(in, line)) {
        ++lineNumber;
        if (line.empty() || line == "\r") {
            continue;
        }
        rows_.push_back({lineNumber, splitCsvLine(line)});
    }
    return true;
}

int CsvTable::column(const std::string& name) const {
    for (std::size_t i = 0; i < header_.size(); ++i) {
        if (header_[i] == name) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool CsvTable::requireColumns(const std::vector<std::string>& names, std::string& error) const {
    std::string missing;
    for (const auto& name : names) {
        if (column(name) < 0) {
            missing += (missing.empty() ? "" : ", ") + name;
        }
    }
    if (!missing.empty()) {
        error = source_ + " is missing the column(s): " + missing;
        return false;
    }
    return true;
}

std::string CsvTable::text(const Row& row, int columnIndex) const {
    if (columnIndex < 0 || columnIndex >= static_cast<int>(row.fields.size())) {
        return "";
    }
    return row.fields[static_cast<std::size_t>(columnIndex)];
}

bool CsvTable::number(const Row& row, const std::string& name, double low, double high,
                      double& value, std::string& error, bool optional,
                      double fallback) const {
    std::string field = text(row, column(name));
    if (optional && field.empty()) {
        value = fallback;
        return true;
    }
    double parsed = 0.0;
    if (!parseNumber(field, parsed) || parsed < low || parsed > high) {
        error = fieldError(source_, row.lineNumber, field, name);
        return false;
    }
    value = parsed;
    return true;
}
