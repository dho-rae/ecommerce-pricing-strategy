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
