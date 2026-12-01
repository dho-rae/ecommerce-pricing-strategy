#ifndef REPORT_HPP
#define REPORT_HPP

#include "competitorPrice.hpp"
#include "productData.hpp"

#include <ostream>
#include <vector>

// Writes the comparison table and pricing recommendation for every product.
// `weeks` is the pricing window: how long the price decision would last.
void writeReport(std::ostream& out, const std::vector<ProductData>& products,
                 const std::vector<CompetitorPrice>& prices, double weeks);

#endif
