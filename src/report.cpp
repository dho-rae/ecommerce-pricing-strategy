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

// Pads to a width counted in characters rather than bytes, so "£" lines up.
std::string pad(const std::string& text, std::size_t width, bool right) {
    std::size_t chars = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0) != 0x80) ++chars;
    }
    std::string space(chars < width ? width - chars : 0, ' ');
    return right ? space + text : text + space;
}

void printRow(std::ostream& out, const std::string& seller, const std::string& shelf,
              const std::string& delivery, const std::string& pays,
              const std::string& margin, const std::string& gcbm) {
    out << "  " << pad(seller, 26, false) << pad(shelf, 11, true) << pad(delivery, 10, true)
        << pad(pays, 14, true) << pad(margin, 9, true) << pad(gcbm, 15, true) << "\n";
}

void analyseProduct(std::ostream& out, const ProductData& product,
                    const std::vector<CompetitorPrice>& allPrices) {
    const std::string& cur = product.currency;
    const std::string& retailer = product.retailer;
    const bool hasTarget = product.targetMargin > 0.0;

    std::vector<CompetitorPrice> rivals;
    for (const auto& c : allPrices) {
        if (c.productCode == product.productCode) {
            rivals.push_back(c);
        }
    }

    double breakEven = product.breakEvenPrice();
    double targetPrice = product.targetPrice();

    out << product.productCode << "  " << product.productName << "\n";
    out << "  Units sold: " << product.unitsSold << "   Returns: " << percent(product.returnsRate)
        << "   Break-even price: " << money(cur, breakEven);
    if (hasTarget) {
        out << "   Target margin: " << percent(product.targetMargin)
            << " (price: " << money(cur, targetPrice) << ")";
    }
    out << "\n\n";

    printRow(out, "Seller", "Price", "Delivery", "Customer pays", "Margin*", "GCBM*");
    printRow(out, retailer, money(cur, product.retailPrice), money(cur, product.deliveryCharge),
             money(cur, product.customerPaysAt(product.retailPrice)),
             percent(product.marginRateAt(product.retailPrice)), money(cur, product.gcbm()));
    for (const auto& c : rivals) {
        // The shelf price at which customers would pay the same at the retailer.
        double matched = c.customerPays() - product.deliveryCharge;
        printRow(out, c.competitor, money(cur, c.retailPrice), money(cur, c.deliveryCharge),
                 money(cur, c.customerPays()), percent(product.marginRateAt(matched)),
                 money(cur, product.gcbmAt(matched)));
    }
    out << "  * " << retailer << "'s margin and GCBM if customers paid the same as at that seller,"
        << " with volume unchanged.\n\n";

    std::string verdict;
    std::ostringstream advice;

    auto cheapest = std::min_element(
        rivals.begin(), rivals.end(), [](const CompetitorPrice& a, const CompetitorPrice& b) {
            return a.customerPays() < b.customerPays();
        });
    double ourTotal = product.customerPaysAt(product.retailPrice);

    if (product.gcbm() <= 0) {
        verdict = "Review costs";
        advice << retailer << " loses money on this product at " << money(cur, product.retailPrice)
               << ". It needs a price of at least " << money(cur, breakEven) << " to break even";
        if (cheapest != rivals.end() &&
            cheapest->customerPays() - product.deliveryCharge < breakEven) {
            advice << ", which would leave customers paying more than at " << cheapest->competitor
                   << ", which charges " << money(cur, cheapest->customerPays())
                   << " including delivery. Changing the price alone won't fix this, so review"
                   << " the bought-in price, fulfilment cost or returns.";
        } else {
            advice << ".";
        }
    } else if (rivals.empty()) {
        verdict = "No competitors";
        advice << "There are no competitor prices for this product, so no change is suggested.";
    } else if (ourTotal <= cheapest->customerPays()) {
        verdict = "Already competitive";
        advice << "Keep the price. Customers pay " << money(cur, ourTotal) << " at " << retailer
               << " including delivery, no more than at the cheapest competitor ("
               << cheapest->competitor << ", " << money(cur, cheapest->customerPays()) << ").";
        if (hasTarget && product.marginRateAt(product.retailPrice) < product.targetMargin) {
            advice << " The margin is " << percent(product.marginRateAt(product.retailPrice))
                   << ", below the " << percent(product.targetMargin) << " target, which needs a"
                   << " price of " << money(cur, targetPrice) << ".";
        }
    } else {
        double gap = ourTotal - cheapest->customerPays();
        double matched = cheapest->customerPays() - product.deliveryCharge;
        double matchedRate = product.marginRateAt(matched);
        advice << "Customers pay " << money(cur, gap) << " more at " << retailer << " than at "
               << cheapest->competitor << ", which charges " << money(cur, cheapest->customerPays())
               << " including delivery. Matching them means a price of " << money(cur, matched);

        if (matched < breakEven) {
            verdict = "Don't match";
            advice << ", below the break-even price of " << money(cur, breakEven)
                   << ", so hold the price.";
        } else if (hasTarget && matched < targetPrice) {
            verdict = "Don't match";
            advice << ", which cuts the margin to " << percent(matchedRate) << ", below the "
                   << percent(product.targetMargin) << " target. Hold the price unless the"
                   << " target can flex.";
        } else {
            verdict = "Can match";
            double currentMargin = product.unitMarginAt(product.retailPrice);
            double matchedMargin = product.unitMarginAt(matched);
            double gcbmLost = product.gcbm() - product.gcbmAt(matched);
            double upliftNeeded = currentMargin / matchedMargin - 1.0;
            advice << ", keeping the margin at " << percent(matchedRate);
            if (hasTarget) {
                advice << ", above the " << percent(product.targetMargin) << " target";
            }
            advice << ". It would cut GCBM by " << money(cur, gcbmLost)
                   << " at current volume, so it pays off only if unit sales rise by at least "
                   << percent(upliftNeeded) << ".";
        }
    }

    out << "  Verdict: " << verdict << "\n";
    out << "  Recommendation: " << advice.str() << "\n\n";
}

}  // namespace

void writeReport(std::ostream& out, const std::vector<ProductData>& products,
                 const std::vector<CompetitorPrice>& prices) {
    for (const auto& product : products) {
        analyseProduct(out, product, prices);
    }
}
