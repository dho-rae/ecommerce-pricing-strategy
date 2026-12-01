#include "productData.hpp"
#include "csv.hpp"


double ProductData::unitMarginAt(double price) const {
    double priceExVat = price / (1.0 + vatRate);
    return priceExVat - boughtInPrice - shippingCost;
}

double ProductData::gcbmAt(double price) const {
    return unitsSold * unitMarginAt(price);
}

double ProductData::gcbm() const {
    return gcbmAt(retailPrice);
}

double ProductData::breakEvenPrice() const {
    return (boughtInPrice + shippingCost) * (1.0 + vatRate);
}

bool ProductData::loadFromCsv(std::istream& in, const std::string& source,
                              std::vector<ProductData>& products, std::string& error) {
    std::string line;
    int lineNumber = 1;
    std::getline(in, line);  // skip the header row

    while (std::getline(in, line)) {
        ++lineNumber;
        if (line.empty() || line == "\r") {
            continue;
        }
        std::vector<std::string> f = splitCsvLine(line);
        if (f.size() != 9) {
            error = source + ", line " + std::to_string(lineNumber) +
                    ": expected 9 columns, found " + std::to_string(f.size());
            return false;
        }

        ProductData p;
        p.retailer = f[0];
        p.productCode = f[1];
        p.productName = f[2];
        p.currency = f[3];

        const char* columns[] = {"retail_price", "units_sold", "bought_in_price",
                                 "shipping_cost", "vat_rate"};
        double values[5];
        for (int k = 0; k < 5; ++k) {
            if (!parseNumber(f[4 + k], values[k])) {
                error = fieldError(source, lineNumber, f[4 + k], columns[k]);
                return false;
            }
        }
        p.retailPrice = values[0];
        p.unitsSold = static_cast<int>(values[1]);
        p.boughtInPrice = values[2];
        p.shippingCost = values[3];
        p.vatRate = values[4];
        products.push_back(p);
    }
    return true;
}
