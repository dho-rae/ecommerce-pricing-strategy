#include "csv.hpp"

#include <sstream>
#include <stdexcept>

std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, ',')) {
        if (!field.empty() && field.back() == '\r') {
            field.pop_back();  // tolerate Windows line endings
        }
        fields.push_back(field);
    }
    return fields;
}

double parseNumber(const std::string& field, const std::string& file,
                   int lineNumber, const std::string& column) {
    try {
        std::size_t used = 0;
        double value = std::stod(field, &used);
        if (used != field.size()) {
            throw std::invalid_argument("trailing characters");
        }
        return value;
    } catch (const std::exception&) {
        throw std::runtime_error(file + ", line " + std::to_string(lineNumber) +
                                 ": '" + field + "' is not a valid " + column);
    }
}
