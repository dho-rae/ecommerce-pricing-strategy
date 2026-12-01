// Browser entry point. Compiled to WebAssembly for the live demo (see web/).
// It runs exactly the same parsing and report code as the desktop program,
// but takes CSV text from the page instead of reading files.

#include "report.hpp"

#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

namespace {
std::string result;  // kept alive between calls so JavaScript can read it
int status = 0;      // 0 = report produced, 1 = input error
}  // namespace

extern "C" {

// Lets JavaScript allocate memory for the CSV text it passes in.
__attribute__((export_name("web_alloc"))) char* webAlloc(unsigned long size) {
    return static_cast<char*>(std::malloc(size));
}

__attribute__((export_name("web_free"))) void webFree(char* ptr) {
    std::free(ptr);
}

// Runs the analysis on two CSV strings and returns the report (or an error
// message) as a null-terminated string.
__attribute__((export_name("analyse"))) const char* analyse(const char* productsCsv,
                                                           const char* pricesCsv,
                                                           double weeks) {
    std::istringstream productsIn(productsCsv);
    std::istringstream pricesIn(pricesCsv);
    std::vector<ProductData> products;
    std::vector<CompetitorPrice> prices;
    std::string error;

    if (!(weeks > 0.0 && weeks <= 520.0)) {
        status = 1;
        result = "The pricing window must be a number of weeks above 0 and up to 520";
        return result.c_str();
    }
    if (!ProductData::loadFromCsv(productsIn, "Products", products, error) ||
        !CompetitorPrice::loadFromCsv(pricesIn, "Competitor prices", prices, error)) {
        status = 1;
        result = error;
        return result.c_str();
    }

    std::ostringstream out;
    writeReport(out, products, prices, weeks);
    status = 0;
    result = out.str();
    return result.c_str();
}

__attribute__((export_name("last_status"))) int lastStatus() {
    return status;
}

}  // extern "C"
