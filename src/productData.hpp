#ifndef PRODUCT_DATA_HPP
#define PRODUCT_DATA_HPP

#include <istream>
#include <string>
#include <vector>

// A product sold by the retailer being analysed, with the sales and cost data
// needed to work out its Gross Contribution Before Marketing (GCBM).
class ProductData {
public:
    std::string retailer;       // the retailer whose pricing is under review
    std::string productCode;
    std::string productName;
    std::string currency;
    double retailPrice = 0.0;   // shelf price, including VAT
    int unitsSold = 0;          // units sold over the period
    double boughtInPrice = 0.0; // what the retailer pays the brand per unit
    double shippingCost = 0.0;  // the retailer's fulfilment cost per unit
    double vatRate = 0.0;       // e.g. 0.20 for UK VAT

    // Margin on a single unit if it sold at `price` (VAT is removed first).
    double unitMarginAt(double price) const;

    // GCBM for the period if every unit had sold at `price`.
    double gcbmAt(double price) const;

    // GCBM at the current retail price.
    double gcbm() const;

    // Lowest shelf price at which a unit stops losing money.
    double breakEvenPrice() const;

    // Reads every product from CSV text with a header row. `source` names the
    // input in error messages. Returns false and fills `error` on bad input.
    static bool loadFromCsv(std::istream& in, const std::string& source,
                            std::vector<ProductData>& products, std::string& error);
};

#endif
