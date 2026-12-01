// Small self-contained checks for the pricing maths and the CSV loader.
// Run with: make test

#include "../src/competitorPrice.hpp"
#include "../src/csv.hpp"
#include "../src/productData.hpp"

#include <cmath>
#include <iostream>
#include <sstream>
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
    p.weeklyUnits = 100;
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
    check(near(p.weeklyGcbm(), 4000.0), "weekly GCBM = weekly units x unit margin");
    check(near(p.weeklyGcbmAt(96.0), 2000.0), "weekly GCBM at a competitor's price");
    check(near(p.breakEvenPrice(), 72.0), "break-even price = costs x (1 + VAT)");
    check(near(p.unitMarginAt(p.breakEvenPrice()), 0.0), "margin is zero at break-even");

    check(splitCsvLine("a,b,,d").size() == 4, "CSV split keeps empty fields");
    check(splitCsvLine("a,b\r").back() == "b", "CSV split strips Windows line endings");
    check(splitCsvLine("a,b,").size() == 3, "CSV split keeps a trailing empty field");

    double value = 0.0;
    check(parseNumber("94.99", value) && near(value, 94.99), "numbers parse");
    check(!parseNumber("12abc", value), "values with trailing text are rejected");
    check(!parseNumber("", value), "empty values are rejected");

    std::istringstream good(
        "retailer,product_code,product_name,currency,retail_price,weekly_units,"
        "bought_in_price,shipping_cost,vat_rate\n"
        "Shop,A1,Widget,£,60,10,20,5,0.2\n");
    std::vector<ProductData> loaded;
    std::string error;
    check(ProductData::loadFromCsv(good, "test", loaded, error) && loaded.size() == 1 &&
              loaded[0].retailer == "Shop" && near(loaded[0].weeklyGcbm(), 250.0),
          "product CSV loads and computes GCBM");

    std::istringstream bad("product_code,competitor,retail_price\nA1,Shop,abc\n");
    std::vector<CompetitorPrice> prices;
    check(!CompetitorPrice::loadFromCsv(bad, "prices", prices, error) &&
              error == "prices, line 2: 'abc' is not a valid retail_price",
          "bad price is reported with its line and column");

    std::istringstream missing("product_code,price\nA1,10\n");
    prices.clear();
    check(!CompetitorPrice::loadFromCsv(missing, "prices", prices, error) &&
              error == "prices is missing the column(s): competitor, retail_price",
          "missing columns are named");

    std::istringstream reordered("delivery_charge,retail_price,competitor,product_code\n"
                                 "3.99,95,JD,A1\n");
    prices.clear();
    check(CompetitorPrice::loadFromCsv(reordered, "prices", prices, error) &&
              prices.size() == 1 && near(prices[0].customerPays(), 98.99),
          "columns can come in any order; customer pays includes delivery");

    // Delivery income, returns and target margin.
    ProductData q = sample();
    q.deliveryCharge = 6.0;  // customer pays 126 in total, net 105
    check(near(q.unitMarginAt(120.0), 105.0 - 50.0 - 10.0), "delivery income is counted");
    q.returnsRate = 0.2;
    // kept 0.8 * (105 - 50) = 44, fulfilment 1.2 * 10 = 12, margin 32
    check(near(q.unitMarginAt(120.0), 32.0), "returns refund the sale and cost fulfilment twice");
    check(near(q.marginRateAt(120.0), 32.0 / (0.8 * 105.0)), "margin rate is a share of revenue kept");
    check(near(q.unitMarginAt(q.breakEvenPrice()), 0.0), "break-even includes delivery and returns");
    q.targetMargin = 0.30;
    check(near(q.marginRateAt(q.targetPrice()), 0.30), "target price hits the target margin");

    std::istringstream outOfRange(
        "retailer,product_code,product_name,currency,retail_price,weekly_units,"
        "bought_in_price,shipping_cost,vat_rate,target_margin\n"
        "Shop,A1,Widget,£,60,10,20,5,0.2,30\n");
    loaded.clear();
    check(!ProductData::loadFromCsv(outOfRange, "test", loaded, error) &&
              error == "test, line 2: '30' is not a valid target_margin",
          "a target margin given as 30 rather than 0.30 is rejected");

    std::cout << (failures == 0 ? "All tests passed.\n" : "Some tests failed.\n");
    return failures == 0 ? 0 : 1;
}
