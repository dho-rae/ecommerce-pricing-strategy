#ifndef COMPETITOR_PRICE_HPP
#define COMPETITOR_PRICE_HPP

#include <string>
#include <vector>

// A competitor's shelf price for one of our products. We only know what
// they charge, not their costs, so this holds no margin data.
struct CompetitorPrice {
    std::string productCode;
    std::string competitor;
    double retailPrice = 0.0;  // including VAT

    static std::vector<CompetitorPrice> loadFromCsv(const std::string& path);
};

#endif
