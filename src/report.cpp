#include "report.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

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

void printRow(std::ostream& out, const std::string& seller, const std::string& price,
              const std::string& gcbm) {
    out << "  " << std::left << std::setw(26) << seller << std::right
              << std::setw(10) << price << std::setw(22) << gcbm << "\n";
}

void analyseProduct(std::ostream& out, const ProductData& product,
                    const std::vector<CompetitorPrice>& allPrices) {
    const std::string& cur = product.currency;

    std::vector<CompetitorPrice> rivals;
    for (const auto& c : allPrices) {
        if (c.productCode == product.productCode) {
            rivals.push_back(c);
        }
    }

    out << product.productCode << "  " << product.productName << "\n";
    out << "  Units sold: " << product.unitsSold
              << "   Break-even price: " << money(cur, product.breakEvenPrice())
              << "\n\n";
    const std::string& retailer = product.retailer;
    printRow(out, "Seller", "Price", retailer + " GCBM*");
    printRow(out, retailer, money(cur, product.retailPrice),
             money(cur, product.gcbm()));
    for (const auto& c : rivals) {
        printRow(out, c.competitor, money(cur, c.retailPrice),
                 money(cur, product.gcbmAt(c.retailPrice)));
    }
    out << "  * GCBM " << retailer
              << " would make selling at that price, with volume unchanged.\n\n";

    // Recommendation
    out << "  Recommendation: ";

    if (rivals.empty()) {
        out << "no competitor prices on file, so no change suggested.\n\n";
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
        out << retailer << " loses money on this product at "
                  << money(cur, product.retailPrice)
                  << ". It needs a price of at least " << money(cur, breakEven)
                  << " to break even";
        if (cheapestPrice < breakEven) {
            out << ", which is above the cheapest competitor ("
                      << cheapest->competitor << ", " << money(cur, cheapestPrice)
                      << "). Price changes alone won't fix this, so review the "
                         "bought-in price or shipping cost.\n\n";
        } else {
            out << ".\n\n";
        }
        return;
    }

    if (product.retailPrice <= cheapestPrice) {
        out << "keep the price. " << retailer
                  << " already matches or beats the cheapest competitor ("
                  << cheapest->competitor << ", " << money(cur, cheapestPrice)
                  << ").\n\n";
        return;
    }

    double gap = product.retailPrice - cheapestPrice;
    if (cheapestPrice <= breakEven) {
        out << retailer << " is " << money(cur, gap) << " above "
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

    out << retailer << " is " << money(cur, gap)
              << " above the cheapest competitor ("
              << cheapest->competitor << ", " << money(cur, cheapestPrice)
              << "). Matching them would cut GCBM by " << money(cur, gcbmLost)
              << " at current volume, so it only pays off if unit sales rise by at least "
              << percent(upliftNeeded) << ". Hold the price unless there is evidence "
              << "of that much demand.\n\n";
}

}  // namespace

void writeReport(std::ostream& out, const std::vector<ProductData>& products,
                 const std::vector<CompetitorPrice>& prices) {
    for (const auto& product : products) {
        analyseProduct(out, product, prices);
    }
}
