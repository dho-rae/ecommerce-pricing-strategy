#include "competitorPrice.hpp"
#include "csv.hpp"

#include <fstream>
#include <stdexcept>

std::vector<CompetitorPrice> CompetitorPrice::loadFromCsv(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Could not open " + path);
    }

    std::vector<CompetitorPrice> prices;
    std::string line;
    int lineNumber = 0;
    std::getline(file, line);  // skip the header row
    ++lineNumber;

    while (std::getline(file, line)) {
        ++lineNumber;
        if (line.empty() || line == "\r") {
            continue;
        }
        std::vector<std::string> f = splitCsvLine(line);
        if (f.size() != 3) {
            throw std::runtime_error(path + ", line " + std::to_string(lineNumber) +
                                     ": expected 3 columns, found " +
                                     std::to_string(f.size()));
        }
        CompetitorPrice c;
        c.productCode = f[0];
        c.competitor = f[1];
        c.retailPrice = parseNumber(f[2], path, lineNumber, "retail_price");
        prices.push_back(c);
    }
    return prices;
}
