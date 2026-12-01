# Competitive Pricing Check

[![build](https://github.com/dho-rae/ecommerce-pricing-strategy/actions/workflows/build.yml/badge.svg)](https://github.com/dho-rae/ecommerce-pricing-strategy/actions/workflows/build.yml)
[![Open in GitHub Codespaces](https://github.com/codespaces/badge.svg)](https://codespaces.new/dho-rae/ecommerce-pricing-strategy)

**[Try the live demo →](https://dho-rae.github.io/ecommerce-pricing-strategy/)** Edit prices and costs, import your own CSV, or switch competitors on and off, and watch the recommendations change. The demo runs this repository's C++ code, compiled to WebAssembly, so nothing is installed and no data leaves your browser.

A small C++ command-line tool that asks a simple retail question: **if a competitor sells the same product for less, should a retailer match their price?**

You give it a retailer's sales and cost figures for each product, plus the prices competitors charge for the same items. It works out the retailer's Gross Contribution Before Marketing (GCBM) at each of those prices and gives a recommendation for every product. The sample data takes the point of view of Net-a-Porter.

## Why I built it

This was the first project of my MSc in Computer Science at Boston University (CS231, Programming with C++, 2023). I chose it because it let me revisit a tool I'd built at work. As a data analyst at an online retailer, I set up a competitor pricing workflow. Competitor prices came from Price2Spy, a price-monitoring service. I calculated margins in Excel, tracked them against predetermined margin targets, and shared the results through AWS QuickSight dashboards.

That workflow did its job, but it had weak spots. It depended on manual updates and on spreadsheet formulas that were easy to break, and it showed where the retailer's prices differed from competitors' without saying what to do about it. Rebuilding the logic in C++, and refining it in 2026, let me fix those weaknesses:

- **Repeatable runs instead of manual updates.** The program reads the input files and produces the full analysis in one step.
- **Validated inputs.** A missing or malformed value stops the run with its file, line and column, so it can't flow silently into a calculation.
- **Explicit decision rules.** Margin comparisons become a recommendation for each product, based on the break-even price and the sales uplift needed to justify matching a competitor.
- **A modular, object-oriented structure.** Products, competitor prices and CSV parsing live in separate components, so adding a product, a competitor or a new rule doesn't mean reworking the rest.

In 2026 I also fixed the build and the original recommendation logic, and replaced the invented prices with real ones. The full list of changes is at the end of this README.

## The question behind it

Matching a cheaper competitor lowers the margin on every unit, so it's only worth doing if the lower price brings in enough extra sales to make up the difference. The tool doesn't try to guess how customers will react. Instead it works out the tipping point: **how much would unit sales need to rise before matching pays off?** The person making the pricing decision can then judge whether that rise is realistic.

## How it decides

For each product:

```
GCBM = units sold × (price ÷ (1 + VAT) − bought-in price − shipping cost)
```

Shelf prices include VAT, so VAT is taken off before costs are subtracted. The recommendation then follows these rules:

| Situation | Recommendation |
|---|---|
| The retailer loses money at its current price | Show the break-even price. If that's above every competitor's price, say the costs need reviewing, because changing the price alone won't fix it. |
| The retailer already matches or beats the cheapest competitor | Keep the price. |
| Matching the cheapest competitor would mean selling below break-even | Hold the price. |
| Matching is still profitable per unit | Show the GCBM the retailer would lose at current volume, and the minimum rise in unit sales needed for matching to be worth it. |

## Data

All prices are in pounds sterling and include 20% UK VAT.

- **Shelf prices are real.** They are full (non-sale) list prices for core colourways on public UK product pages in December 2026 (see [Price sources](#price-sources)). Prices change and vary by colourway, so treat them as a snapshot. Mr Porter is left out because it belongs to the same group as Net-a-Porter.
- **Units sold, bought-in prices and shipping costs are illustrative.** Retailers don't publish these, so I chose plausible values to show the method. Bought-in prices assume a typical wholesale price of a little under half the shelf price, and shipping is a flat £6.50 per unit.

| File | Columns |
|---|---|
| `data/retailer_products.csv` | `retailer, product_code, product_name, currency, retail_price, units_sold, bought_in_price, shipping_cost, vat_rate` |
| `data/competitor_prices.csv` | `product_code, competitor, retail_price` |

## Results

```
NAP001  Birkenstock Arizona suede sandals
  Units sold: 2000   Break-even price: £65.40

  Seller                         Price    Net-a-Porter GCBM*
  Net-a-Porter                £105.00           £66,000.00
  Birkenstock (brand site)    £105.00           £66,000.00
  Selfridges                  £105.00           £66,000.00
  * GCBM Net-a-Porter would make selling at that price, with volume unchanged.

  Recommendation: keep the price. Net-a-Porter already matches or beats the cheapest competitor (Birkenstock (brand site), £105.00).

NAP002  adidas Originals Samba OG leather sneakers
  Units sold: 3000   Break-even price: £59.40

  Seller                         Price    Net-a-Porter GCBM*
  Net-a-Porter                £100.00          £101,500.00
  adidas (brand site)          £95.00           £89,000.00
  JD Sports                    £95.00           £89,000.00
  Selfridges                   £94.99           £88,975.00
  * GCBM Net-a-Porter would make selling at that price, with volume unchanged.

  Recommendation: Net-a-Porter is £5.01 above the cheapest competitor (Selfridges, £94.99). Matching them would cut GCBM by £12,525.00 at current volume, so it only pays off if unit sales rise by at least 14.1%. Hold the price unless there is evidence of that much demand.
```

The Birkenstock costs the same everywhere, which is what you'd expect from a brand that keeps a tight grip on its retail prices. Net-a-Porter charges £5 more than everyone else for the Samba. Matching that price would only pay off if it brought in roughly one extra sale for every seven it already makes.

## How to run

**In the browser:** open the [live demo](https://dho-rae.github.io/ecommerce-pricing-strategy/), or click the Codespaces button above for a ready-made environment with the code already built (you'll need a GitHub account), then type `make run`.

**On your own machine:** you'll need a C++17 compiler such as `g++` or `clang++`.

```bash
make            # build ./pricing_analysis
make run        # run it on the files in data/
make test       # run the checks in tests/
```

To use your own data, pass the two CSV paths:

```bash
./pricing_analysis my_products.csv my_competitor_prices.csv
```

If a file is missing or a value isn't a number, the program stops and tells you the file, line and column. Every push to GitHub is built and tested on Linux and macOS.

## How the browser demo works

The same parsing and report code that powers the command-line program is compiled with Clang to WebAssembly (`make wasm`). A small entry point, `src/web.cpp`, takes CSV text from the page in place of files, and `web/pricing.js` loads the module with a minimal built-in WASI shim, so the page has no third-party dependencies. The page adds CSV import and copy for both tables, so data exported from a spreadsheet or a price-monitoring tool can be dropped straight in, and lets you switch individual competitors, or single price rows, in and out of the analysis. On every push to `main`, a GitHub Actions workflow builds the module, checks that its output is identical to the desktop build's, and publishes `web/` to GitHub Pages.

## Project structure

```
src/
  main.cpp             command-line entry point: opens the files, prints the report
  report.*             comparison table and pricing recommendation
  productData.*        the retailer's product: costs, GCBM, break-even price
  competitorPrice.*    a competitor's shelf price for the same product
  csv.*                CSV line splitting and number parsing
  web.cpp              browser entry point for the WebAssembly build
tests/                 checks for the pricing maths and CSV loading
web/                   live demo page and WebAssembly loader
data/                  input files
```

## Limitations

- The costs and volumes are made up, so the GCBM figures show how the method works, not Net-a-Porter's real margins.
- The tool uses current volume as its baseline and doesn't model demand. The uplift figure is a threshold to test against, not a forecast.
- It only compares against the cheapest competitor. Delivery charges, returns, discount codes and loyalty schemes all change what a customer actually pays, and none of them are included.
- Competitor prices are entered by hand or imported as CSV; the tool doesn't collect them. In practice they'd come from a price-monitoring service such as Price2Spy, which is how my original Excel version was fed. A CSV export from such a tool can be imported into the demo once its columns are named to match.
- The CSV reader is deliberately simple. It expects a header row and no commas inside fields.

## What changed in the 2026 rework

- **It builds anywhere.** The original only compiled in Xcode (it was missing a `<limits>` include) and read its data from hard-coded paths on my old laptop.
- **The recommendations hold up.** The original told one product to move to a price that still lost money. It told another to cut its price by 25%, which at constant volume would have more than halved its GCBM.
- **The labels are honest.** Figures labelled "competitor GCBM" were really the retailer's own margin at each competitor's price. The competitor data now holds only a price, and the output says whose GCBM is shown.
- **VAT is handled correctly.** It's now removed from the shelf price (`price ÷ 1.2`), not taken off as a flat 21%.
- **Errors are return values, not exceptions.** Parsing reports problems through return values, which keeps the control flow explicit and lets the same code compile for the browser, where the WebAssembly C++ library has no exception support.
- **New:** shared CSV parsing with input validation, a Makefile, tests, automated builds, a live browser demo and real shelf prices.

## Price sources

Full-price UK list prices, checked December 2026:

- Birkenstock Arizona suede: [Net-a-Porter](https://www.net-a-porter.com/en-gb/shop/product/birkenstock/shoes/flat/arizona-suede-sandals/1647597332475042), [Birkenstock UK](https://www.birkenstock.com/gb/arizona-suede-leather/arizona-core-suedeleather-0-eva-u.html), [Selfridges](https://www.selfridges.com/GB/en/product/birkenstock-arizona-two-strap-suede-sandals_R04623016/)
- adidas Samba OG: [Net-a-Porter](https://www.net-a-porter.com/en-gb/shop/product/0400663564923), [adidas UK](https://www.adidas.co.uk/-/B75806.html), [JD Sports](https://www.jdsports.co.uk/product/red-adidas-originals-samba-og-shoes/19692537/), [Selfridges](https://www.selfridges.com/GB/en/product/adidas-samba-og-logo-print-leather-low-top-trainers_R04213117)

## Licence

MIT. See [LICENSE](LICENSE).
