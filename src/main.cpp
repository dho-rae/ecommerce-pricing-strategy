// Competitive pricing check for an online retailer.
//
// For each product a retailer sells, compares its shelf price with
// competitors', works out what the retailer's GCBM would be at each
// competitor's price, and says whether matching the cheapest one could pay off.
//
// Usage: pricing_analysis [retailer_products.csv] [competitor_prices.csv]

#include "competitorPrice.hpp"
#include "productData.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

// Formats an amount as e.g. "£12,525.00" or "-£1,050.50".
std::string money(const std::string& currency, double amount) {
    std::ostringstream digits;
    digits << std::fixed << std::setprecision(2) << std::fabs(amount);
    std::string text = digits.str();
    for (int i = static_cast<int>(text.find('.')) - 3; i > 0; i -= 3) {
        text.insert(static_cast<std::size_t>(i), ",");
    }
    return (amount < 0 ? "-" : "") + currency + text;
}

std::string percent(double fraction) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << fraction * 100.0 << "%";
    return out.str();
}

void printRow(const std::string& seller, const std::string& price,
              const std::string& gcbm) {
    std::cout << "  " << std::left << std::setw(26) << seller << std::right
              << std::setw(10) << price << std::setw(22) << gcbm << "\n";
}

void analyseProduct(const ProductData& product,
                    const std::vector<CompetitorPrice>& allPrices) {
    const std::string& cur = product.currency;

    std::vector<CompetitorPrice> rivals;
    for (const auto& c : allPrices) {
        if (c.productCode == product.productCode) {
            rivals.push_back(c);
        }
    }

    std::cout << product.productCode << "  " << product.productName << "\n";
    std::cout << "  Units sold: " << product.unitsSold
              << "   Break-even price: " << money(cur, product.breakEvenPrice())
              << "\n\n";
    const std::string& retailer = product.retailer;
    printRow("Seller", "Price", retailer + " GCBM*");
    printRow(retailer, money(cur, product.retailPrice),
             money(cur, product.gcbm()));
    for (const auto& c : rivals) {
        printRow(c.competitor, money(cur, c.retailPrice),
                 money(cur, product.gcbmAt(c.retailPrice)));
    }
    std::cout << "  * GCBM " << retailer
              << " would make selling at that price, with volume unchanged.\n\n";

    // Recommendation
    std::cout << "  Recommendation: ";

    if (rivals.empty()) {
        std::cout << "no competitor prices on file, so no change suggested.\n\n";
        return;
    }

    auto cheapest = std::min_element(
        rivals.begin(), rivals.end(),
        [](const CompetitorPrice& a, const CompetitorPrice& b) {
            return a.retailPrice < b.retailPrice;
        });
    double cheapestPrice = cheapest->retailPrice;
    double breakEven = product.breakEvenPrice();

    if (product.gcbm() <= 0) {
        std::cout << retailer << " loses money on this product at "
                  << money(cur, product.retailPrice)
                  << ". It needs a price of at least " << money(cur, breakEven)
                  << " to break even";
        if (cheapestPrice < breakEven) {
            std::cout << ", which is above the cheapest competitor ("
                      << cheapest->competitor << ", " << money(cur, cheapestPrice)
                      << "). Price changes alone won't fix this, so review the "
                         "bought-in price or shipping cost.\n\n";
        } else {
            std::cout << ".\n\n";
        }
        return;
    }

    if (product.retailPrice <= cheapestPrice) {
        std::cout << "keep the price. " << retailer
                  << " already matches or beats the cheapest competitor ("
                  << cheapest->competitor << ", " << money(cur, cheapestPrice)
                  << ").\n\n";
        return;
    }

    double gap = product.retailPrice - cheapestPrice;
    if (cheapestPrice <= breakEven) {
        std::cout << retailer << " is " << money(cur, gap) << " above "
                  << cheapest->competitor << ", but matching them would mean "
                  << "selling below break-even, so hold the price.\n\n";
        return;
    }

    // Matching the cheapest rival lowers margin per unit, so it only pays off
    // if enough extra units are sold. Work out how many.
    double currentMargin = product.unitMarginAt(product.retailPrice);
    double matchedMargin = product.unitMarginAt(cheapestPrice);
    double gcbmLost = product.gcbm() - product.gcbmAt(cheapestPrice);
    double upliftNeeded = currentMargin / matchedMargin - 1.0;

    std::cout << retailer << " is " << money(cur, gap)
              << " above the cheapest competitor ("
              << cheapest->competitor << ", " << money(cur, cheapestPrice)
              << "). Matching them would cut GCBM by " << money(cur, gcbmLost)
              << " at current volume, so it only pays off if unit sales rise by at least "
              << percent(upliftNeeded) << ". Hold the price unless there is evidence "
              << "of that much demand.\n\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string productsPath = argc > 1 ? argv[1] : "data/retailer_products.csv";
    std::string pricesPath = argc > 2 ? argv[2] : "data/competitor_prices.csv";

    try {
        std::vector<ProductData> products = ProductData::loadFromCsv(productsPath);
        std::vector<CompetitorPrice> prices = CompetitorPrice::loadFromCsv(pricesPath);

        for (const auto& product : products) {
            analyseProduct(product, prices);
        }
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
