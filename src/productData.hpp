#ifndef PRODUCT_DATA_HPP
#define PRODUCT_DATA_HPP

#include <istream>
#include <string>
#include <vector>

// A product sold by the retailer being analysed, with the sales and cost data
// needed to work out its Gross Contribution Before Marketing (GCBM).
//
// All prices include VAT. Delivery is treated per unit, as if each order
// holds one item.
class ProductData {
public:
    std::string retailer;         // the retailer whose pricing is under review
    std::string productCode;
    std::string productName;
    std::string currency;
    double retailPrice = 0.0;     // shelf price
    int unitsSold = 0;            // units sold over the period
    double boughtInPrice = 0.0;   // what the retailer pays the brand per unit
    double shippingCost = 0.0;    // the retailer's fulfilment cost per unit
    double vatRate = 0.0;         // e.g. 0.20 for UK VAT
    double deliveryCharge = 0.0;  // what the customer pays the retailer for delivery
    double paymentFeeRate = 0.0;  // card and checkout fees, as a share of what the customer pays
    double targetMargin = 0.0;    // target share of net revenue kept as margin, e.g. 0.30

    // What the customer pays in total at a given shelf price.
    double customerPaysAt(double price) const;

    // Revenue after VAT at a given shelf price, including delivery income.
    double netRevenueAt(double price) const;

    // Margin on a single unit at a given shelf price.
    double unitMarginAt(double price) const;

    // Unit margin as a share of net revenue.
    double marginRateAt(double price) const;

    // GCBM for the period if every unit had sold at `price`.
    double gcbmAt(double price) const;

    // GCBM at the current shelf price.
    double gcbm() const;

    // Lowest shelf price that keeps `rate` of net revenue as margin.
    double priceForMargin(double rate) const;

    // Lowest shelf price at which a unit stops losing money.
    double breakEvenPrice() const;

    // Lowest shelf price that meets the target margin.
    double targetPrice() const;

    // Reads every product from CSV text with a header row. Columns are matched
    // by name; delivery_charge, payment_fee_rate and target_margin are optional
    // and default to 0. `source` names the input in error messages. Returns
    // false and fills `error` on bad input.
    static bool loadFromCsv(std::istream& in, const std::string& source,
                            std::vector<ProductData>& products, std::string& error);
};

#endif
