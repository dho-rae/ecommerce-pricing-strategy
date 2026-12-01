// Competitive pricing check for an online retailer.
//
// For each product a retailer sells, compares its shelf price with
// competitors', works out what the retailer's GCBM would be at each
// competitor's price, and says whether matching the cheapest one could pay off.
//
// Usage: pricing_analysis [retailer_products.csv] [competitor_prices.csv] [weeks]
// `weeks` is the pricing window, the number of weeks the price decision covers
// (default 12).

#include "csv.hpp"
#include "report.hpp"

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    std::string productsPath = argc > 1 ? argv[1] : "data/retailer_products.csv";
    std::string pricesPath = argc > 2 ? argv[2] : "data/competitor_prices.csv";
    double weeks = 12.0;
    if (argc > 3 && (!parseNumber(argv[3], weeks) || weeks <= 0.0 || weeks > 520.0)) {
        std::cerr << "Error: the pricing window must be a number of weeks above 0 and up to 520\n";
        return 1;
    }

    std::ifstream productsFile(productsPath);
    std::ifstream pricesFile(pricesPath);
    if (!productsFile || !pricesFile) {
        std::cerr << "Error: could not open " << (productsFile ? pricesPath : productsPath)
                  << "\n";
        return 1;
    }

    std::vector<ProductData> products;
    std::vector<CompetitorPrice> prices;
    std::string error;
    if (!ProductData::loadFromCsv(productsFile, productsPath, products, error) ||
        !CompetitorPrice::loadFromCsv(pricesFile, pricesPath, prices, error)) {
        std::cerr << "Error: " << error << "\n";
        return 1;
    }

    writeReport(std::cout, products, prices, weeks);
    return 0;
}
