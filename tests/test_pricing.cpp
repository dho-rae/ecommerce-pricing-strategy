// Small self-contained checks for the pricing maths and the CSV loader.
// Run with: make test

#include "../src/competitorPrice.hpp"
#include "../src/csv.hpp"
#include "../src/productData.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

int failures = 0;

void check(bool ok, const std::string& name) {
    std::cout << (ok ? "  pass  " : "  FAIL  ") << name << "\n";
    if (!ok) ++failures;
}

bool near(double a, double b) { return std::fabs(a - b) < 1e-6; }

ProductData sample() {
    ProductData p;
    p.retailer = "Test Retailer";
    p.productCode = "T1";
    p.retailPrice = 120.0;
    p.unitsSold = 100;
    p.boughtInPrice = 50.0;
    p.shippingCost = 10.0;
    p.vatRate = 0.20;
    return p;
}

}  // namespace

int main() {
    ProductData p = sample();

    // 120 inc. VAT = 100 ex. VAT; 100 - 50 - 10 = 40 per unit
    check(near(p.unitMarginAt(120.0), 40.0), "unit margin removes VAT before costs");
    check(near(p.gcbm(), 4000.0), "GCBM = units x unit margin");
    check(near(p.gcbmAt(96.0), 2000.0), "GCBM at a competitor's price");
    check(near(p.breakEvenPrice(), 72.0), "break-even price = costs x (1 + VAT)");
    check(near(p.unitMarginAt(p.breakEvenPrice()), 0.0), "margin is zero at break-even");

    check(splitCsvLine("a,b,,d").size() == 4, "CSV split keeps empty fields");
    check(splitCsvLine("a,b\r").back() == "b", "CSV split strips Windows line endings");

    bool threw = false;
    try {
        parseNumber("12abc", "file.csv", 3, "retail_price");
    } catch (const std::runtime_error&) {
        threw = true;
    }
    check(threw, "non-numeric values are rejected");

    const char* path = "test_products.csv";
    {
        std::ofstream out(path);
        out << "retailer,product_code,product_name,currency,retail_price,units_sold,"
               "bought_in_price,shipping_cost,vat_rate\n"
            << "Shop,A1,Widget,£,60,10,20,5,0.2\n";
    }
    auto loaded = ProductData::loadFromCsv(path);
    check(loaded.size() == 1 && loaded[0].retailer == "Shop" &&
              near(loaded[0].gcbm(), 250.0),
          "product CSV loads and computes GCBM");
    std::remove(path);

    std::cout << (failures == 0 ? "All tests passed.\n" : "Some tests failed.\n");
    return failures == 0 ? 0 : 1;
}
