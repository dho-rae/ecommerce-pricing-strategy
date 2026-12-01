#include "competitorPrice.hpp"
#include "csv.hpp"

bool CompetitorPrice::loadFromCsv(std::istream& in, const std::string& source,
                                  std::vector<CompetitorPrice>& prices, std::string& error) {
    std::string line;
    int lineNumber = 1;
    std::getline(in, line);  // skip the header row

    while (std::getline(in, line)) {
        ++lineNumber;
        if (line.empty() || line == "\r") {
            continue;
        }
        std::vector<std::string> f = splitCsvLine(line);
        if (f.size() != 3) {
            error = source + ", line " + std::to_string(lineNumber) +
                    ": expected 3 columns, found " + std::to_string(f.size());
            return false;
        }
        CompetitorPrice c;
        c.productCode = f[0];
        c.competitor = f[1];
        if (!parseNumber(f[2], c.retailPrice)) {
            error = fieldError(source, lineNumber, f[2], "retail_price");
            return false;
        }
        prices.push_back(c);
    }
    return true;
}
