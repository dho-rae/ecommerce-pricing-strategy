#ifndef PRODUCT_DATA_HPP
#define PRODUCT_DATA_HPP

#include <istream>
#include <string>
#include <vector>

// A product sold by the retailer being analysed, with the sales and cost data
// needed to work out its Gross Contribution Before Marketing (GCBM).
//
// All prices include VAT. Delivery is treated per unit, as if each order
// holds one item. Returned items are refunded in full (delivery fee
// included), go back into stock to be sold again, and cost the retailer
// fulfilment both ways.
class ProductData {
public:
    std::string retailer;         // the retailer whose pricing is under review
    std::string productCode;
    std::string productName;
    std::string currency;
    double retailPrice = 0.0;     // shelf price
    double weeklyUnits = 0.0;     // average units sent to customers per week
    double boughtInPrice = 0.0;   // what the retailer pays the brand per unit
    double shippingCost = 0.0;    // the retailer's cost to pick, pack and ship one unit
    double vatRate = 0.0;         // e.g. 0.20 for UK VAT
    double deliveryCharge = 0.0;  // delivery fee the customer pays the retailer
    double returnsRate = 0.0;     // share of units sent that come back, e.g. 0.20
    double targetMargin = 0.0;    // target share of net revenue kept as margin, e.g. 0.30

    // What the customer pays in total at a given shelf price.
    double customerPaysAt(double price) const;

    // Revenue after VAT from one order that is kept, including delivery income.
    double netRevenueAt(double price) const;

    // Margin per unit sent, after returns, at a given shelf price.
    double unitMarginAt(double price) const;

    // Margin as a share of the revenue the retailer keeps after returns.
    double marginRateAt(double price) const;

    // GCBM per week if every unit sold at `price`, at current weekly sales.
    double weeklyGcbmAt(double price) const;

    // Weekly GCBM at the current shelf price.
    double weeklyGcbm() const;

    // Lowest shelf price that keeps `rate` of net revenue as margin.
    double priceForMargin(double rate) const;

    // Lowest shelf price at which a unit stops losing money.
    double breakEvenPrice() const;

    // Lowest shelf price that meets the target margin.
    double targetPrice() const;

    // Reads every product from CSV text with a header row. Columns are matched
    // by name; delivery_charge, returns_rate and target_margin are optional
    // and default to 0. `source` names the input in error messages. Returns
    // false and fills `error` on bad input.
    static bool loadFromCsv(std::istream& in, const std::string& source,
                            std::vector<ProductData>& products, std::string& error);
};

#endif
