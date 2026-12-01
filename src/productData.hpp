#ifndef PRODUCT_DATA_HPP
#define PRODUCT_DATA_HPP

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

    // Reads every product from a CSV file with a header row.
    static std::vector<ProductData> loadFromCsv(const std::string& path);
};

#endif
