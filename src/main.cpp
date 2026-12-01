// Competitive pricing check for an online retailer.
//
// For each product a retailer sells, compares its shelf price with
// competitors', works out what the retailer's GCBM would be at each
// competitor's price, and says whether matching the cheapest one could pay off.
//
// Usage: pricing_analysis [retailer_products.csv] [competitor_prices.csv]

#include "report.hpp"

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    std::string productsPath = argc > 1 ? argv[1] : "data/retailer_products.csv";
    std::string pricesPath = argc > 2 ? argv[2] : "data/competitor_prices.csv";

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

    writeReport(std::cout, products, prices);
    return 0;
}
