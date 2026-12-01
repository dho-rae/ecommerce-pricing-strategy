#include "productData.hpp"
#include "csv.hpp"

#include <limits>

double ProductData::customerPaysAt(double price) const {
    return price + deliveryCharge;
}

double ProductData::netRevenueAt(double price) const {
    return customerPaysAt(price) / (1.0 + vatRate);
}

double ProductData::unitMarginAt(double price) const {
    double paymentFee = paymentFeeRate * customerPaysAt(price);
    return netRevenueAt(price) - paymentFee - boughtInPrice - shippingCost;
}

double ProductData::marginRateAt(double price) const {
    double net = netRevenueAt(price);
    return net > 0.0 ? unitMarginAt(price) / net : 0.0;
}

double ProductData::gcbmAt(double price) const {
    return unitsSold * unitMarginAt(price);
}

double ProductData::gcbm() const {
    return gcbmAt(retailPrice);
}

// Solves  margin(p) = rate * netRevenue(p)  for the shelf price p.
// With T = p + delivery (what the customer pays):
//   T / (1 + VAT) - fee * T - costs = rate * T / (1 + VAT)
//   T = costs / ((1 - rate) / (1 + VAT) - fee)
double ProductData::priceForMargin(double rate) const {
    double keptPerPound = (1.0 - rate) / (1.0 + vatRate) - paymentFeeRate;
    if (keptPerPound <= 0.0) {
        return std::numeric_limits<double>::infinity();  // no price can reach this margin
    }
    return (boughtInPrice + shippingCost) / keptPerPound - deliveryCharge;
}

double ProductData::breakEvenPrice() const {
    return priceForMargin(0.0);
}

double ProductData::targetPrice() const {
    return priceForMargin(targetMargin);
}

bool ProductData::loadFromCsv(std::istream& in, const std::string& source,
                              std::vector<ProductData>& products, std::string& error) {
    CsvTable table;
    if (!table.read(in, source, error) ||
        !table.requireColumns({"retailer", "product_code", "product_name", "currency",
                               "retail_price", "units_sold", "bought_in_price",
                               "shipping_cost", "vat_rate"},
                              error)) {
        return false;
    }

    const double big = 1e9;
    for (const auto& row : table.rows()) {
        ProductData p;
        p.retailer = table.text(row, table.column("retailer"));
        p.productCode = table.text(row, table.column("product_code"));
        p.productName = table.text(row, table.column("product_name"));
        p.currency = table.text(row, table.column("currency"));
        double units = 0.0;
        if (!table.number(row, "retail_price", 0.0, big, p.retailPrice, error) ||
            !table.number(row, "units_sold", 0.0, big, units, error) ||
            !table.number(row, "bought_in_price", 0.0, big, p.boughtInPrice, error) ||
            !table.number(row, "shipping_cost", 0.0, big, p.shippingCost, error) ||
            !table.number(row, "vat_rate", 0.0, 1.0, p.vatRate, error) ||
            !table.number(row, "delivery_charge", 0.0, big, p.deliveryCharge, error, true) ||
            !table.number(row, "payment_fee_rate", 0.0, 0.5, p.paymentFeeRate, error, true) ||
            !table.number(row, "target_margin", 0.0, 0.9, p.targetMargin, error, true)) {
            return false;
        }
        p.unitsSold = static_cast<int>(units);
        products.push_back(p);
    }
    return true;
}
