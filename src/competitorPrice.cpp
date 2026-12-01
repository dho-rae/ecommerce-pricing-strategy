#include "competitorPrice.hpp"
#include "csv.hpp"

bool CompetitorPrice::loadFromCsv(std::istream& in, const std::string& source,
                                  std::vector<CompetitorPrice>& prices, std::string& error) {
    CsvTable table;
    if (!table.read(in, source, error) ||
        !table.requireColumns({"product_code", "competitor", "retail_price"}, error)) {
        return false;
    }
    const double big = 1e9;
    for (const auto& row : table.rows()) {
        CompetitorPrice c;
        c.productCode = table.text(row, table.column("product_code"));
        c.competitor = table.text(row, table.column("competitor"));
        if (!table.number(row, "retail_price", 0.0, big, c.retailPrice, error) ||
            !table.number(row, "delivery_charge", 0.0, big, c.deliveryCharge, error, true)) {
            return false;
        }
        prices.push_back(c);
    }
    return true;
}
