#ifndef COMPETITOR_PRICE_HPP
#define COMPETITOR_PRICE_HPP

#include <istream>
#include <string>
#include <vector>

// A competitor's shelf price for a product the retailer also sells. The tool only
// knows what they charge, not their costs, so this holds no margin data.
struct CompetitorPrice {
    std::string productCode;
    std::string competitor;
    double retailPrice = 0.0;  // including VAT

    // Reads competitor prices from CSV text with a header row. Returns false
    // and fills `error` on bad input.
    static bool loadFromCsv(std::istream& in, const std::string& source,
                            std::vector<CompetitorPrice>& prices, std::string& error);
};

#endif
