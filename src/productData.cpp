#include "productData.hpp"
#include "csv.hpp"

#include <fstream>
#include <stdexcept>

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

std::vector<ProductData> ProductData::loadFromCsv(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Could not open " + path);
    }

    std::vector<ProductData> products;
    std::string line;
    int lineNumber = 0;
    std::getline(file, line);  // skip the header row
    ++lineNumber;

    while (std::getline(file, line)) {
        ++lineNumber;
        if (line.empty() || line == "\r") {
            continue;
        }
        std::vector<std::string> f = splitCsvLine(line);
        if (f.size() != 8) {
            throw std::runtime_error(path + ", line " + std::to_string(lineNumber) +
                                     ": expected 8 columns, found " +
                                     std::to_string(f.size()));
        }
        ProductData p;
        p.productCode = f[0];
        p.productName = f[1];
        p.currency = f[2];
        p.retailPrice = parseNumber(f[3], path, lineNumber, "retail_price");
        p.unitsSold = static_cast<int>(parseNumber(f[4], path, lineNumber, "units_sold"));
        p.boughtInPrice = parseNumber(f[5], path, lineNumber, "bought_in_price");
        p.shippingCost = parseNumber(f[6], path, lineNumber, "shipping_cost");
        p.vatRate = parseNumber(f[7], path, lineNumber, "vat_rate");
        products.push_back(p);
    }
    return products;
}
