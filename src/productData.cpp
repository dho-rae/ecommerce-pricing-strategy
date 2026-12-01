#include "productData.hpp"
#include "csv.hpp"

#include <limits>

double ProductData::customerPaysAt(double price) const {
    return price + deliveryCharge;
}

double ProductData::netRevenueAt(double price) const {
    return customerPaysAt(price) / (1.0 + vatRate);
}

// Per unit sent: a share (1 - r) is kept, earning net revenue and costing
// the bought-in price; every unit costs fulfilment once, and returns cost it
// again on the way back.
double ProductData::unitMarginAt(double price) const {
    double kept = 1.0 - returnsRate;
    return kept * (netRevenueAt(price) - boughtInPrice) - (1.0 + returnsRate) * shippingCost;
}

double ProductData::marginRateAt(double price) const {
    double revenueKept = (1.0 - returnsRate) * netRevenueAt(price);
    return revenueKept > 0.0 ? unitMarginAt(price) / revenueKept : 0.0;
}

double ProductData::gcbmAt(double price) const {
    return unitsSold * unitMarginAt(price);
}

double ProductData::gcbm() const {
    return gcbmAt(retailPrice);
}

// Solves  margin(p) = rate * revenueKept(p)  for the shelf price p.
// With k = 1 - returns and N = net revenue per kept order:
//   k (N - bought) - (1 + returns) shipping = rate k N
//   N = (k bought + (1 + returns) shipping) / (k (1 - rate))
// and the shelf price is N (1 + VAT) - delivery fee.
double ProductData::priceForMargin(double rate) const {
    double kept = 1.0 - returnsRate;
    double denominator = kept * (1.0 - rate);
    if (denominator <= 0.0) {
        return std::numeric_limits<double>::infinity();  // no price can reach this margin
    }
    double net = (kept * boughtInPrice + (1.0 + returnsRate) * shippingCost) / denominator;
    return net * (1.0 + vatRate) - deliveryCharge;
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
            !table.number(row, "returns_rate", 0.0, 0.9, p.returnsRate, error, true) ||
            !table.number(row, "target_margin", 0.0, 0.9, p.targetMargin, error, true)) {
            return false;
        }
        p.unitsSold = static_cast<int>(units);
        products.push_back(p);
    }
    return true;
}
