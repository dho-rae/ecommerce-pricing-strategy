#ifndef COMPETITOR_PRICE_HPP
#define COMPETITOR_PRICE_HPP

#include <istream>
#include <string>
#include <vector>

// A competitor's price for a product the retailer also sells. The tool only
// knows what they charge, not their costs, so this holds no margin data.
struct CompetitorPrice {
    std::string productCode;
    std::string competitor;
    double retailPrice = 0.0;     // shelf price, including VAT
    double deliveryCharge = 0.0;  // what the customer pays them for delivery

    double customerPays() const { return retailPrice + deliveryCharge; }

    // Reads competitor prices from CSV text with a header row. Columns are
    // matched by name; delivery_charge is optional and defaults to 0.
    // Returns false and fills `error` on bad input.
    static bool loadFromCsv(std::istream& in, const std::string& source,
                            std::vector<CompetitorPrice>& prices, std::string& error);
};

#endif
