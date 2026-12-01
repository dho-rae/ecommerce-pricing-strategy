# Competitive Pricing Check

[![build](https://github.com/dho-rae/ecommerce-pricing-strategy/actions/workflows/build.yml/badge.svg)](https://github.com/dho-rae/ecommerce-pricing-strategy/actions/workflows/build.yml)
[![Open in GitHub Codespaces](https://github.com/codespaces/badge.svg)](https://codespaces.new/dho-rae/ecommerce-pricing-strategy)

**[Try the live demo →](https://dho-rae.github.io/ecommerce-pricing-strategy/)** Edit prices and costs, import your own CSV, or switch competitors on and off, and watch the recommendations change. The demo runs this repository's C++ code, compiled to WebAssembly, so nothing is installed and no data leaves your browser.

A small C++ command-line tool that asks a simple retail question: **if a competitor sells the same product for less, should a retailer match their price?**

You give it a retailer's sales and cost figures for each product, plus the prices competitors charge for the same items. It works out the retailer's Gross Contribution Before Marketing (GCBM) at each of those prices and gives a recommendation for every product. The sample data takes the point of view of Net-a-Porter.

## Why I built it

This was the first project of my MSc in Computer Science at Boston University (CS231, Programming with C++, 2023). I chose it because it let me explore a problem I'd worked on as a data analyst at an online retailer, where I built a competitor pricing check for one of its sales channels. Competitor prices came from Price2Spy, a price-monitoring service. I calculated margins in Excel, tracked them against predetermined margin targets, and shared the results through AWS QuickSight dashboards. This project isn't a copy of that tool: it's a separate, general-purpose take on the same question, built from scratch around public data.

That workflow did its job, but it had weak spots. It depended on manual updates and on spreadsheet formulas that were easy to break, and it showed where the retailer's prices differed from competitors' without saying what to do about it. Building this project in C++, and refining it in 2026, let me design around those weaknesses from the start:

- **Repeatable runs instead of manual updates.** The program reads the input files and produces the full analysis in one step.
- **Validated inputs.** A missing or malformed value stops the run with its file, line and column, so it can't flow silently into a calculation.
- **Explicit decision rules.** Margin comparisons become a recommendation for each product, based on the break-even price and the sales uplift needed to justify matching a competitor.
- **A modular, object-oriented structure.** Products, competitor prices and CSV parsing live in separate components, so adding a product, a competitor or a new rule doesn't mean reworking the rest.

In 2026 I also fixed the build and the original recommendation logic, and replaced the invented prices with real ones. The full list of changes is at the end of this README.

## The question behind it

Matching a cheaper competitor lowers the margin on every unit, so it's only worth doing if the lower price brings in enough extra sales to make up the difference, and if the margin that's left still meets the retailer's target. The tool compares what customers actually pay, including delivery. It doesn't try to guess how customers will react. Instead it works out the tipping point: **how much would unit sales need to rise before matching pays off?** The person making the pricing decision can then judge whether that rise is realistic.

## How it decides

For each product, at a given shelf price:

```
customer pays  = shelf price + delivery fee
net revenue    = customer pays ÷ (1 + VAT)                      per order kept
unit margin    = (1 − returns) × (net revenue − bought-in price)
                 − (1 + returns) × fulfilment cost              per unit sent
margin rate    = unit margin ÷ ((1 − returns) × net revenue)
weekly GCBM    = weekly sales × unit margin
window GCBM    = weekly GCBM × pricing window (weeks)
```

Prices include VAT, so VAT is taken off before costs are subtracted. The **delivery fee** is what the customer pays the retailer for delivery, so it counts as income. The **fulfilment cost** is what it costs the retailer to pick, pack and ship each unit. Returned items are refunded in full, delivery fee included, and go back into stock to be sold again, but they cost fulfilment twice: once out and once back. Delivery is treated per unit, as if each order holds one item.

Sales are a weekly rate, and the **pricing window** is how many weeks the price decision would last, such as the weeks left in a season. It defaults to 12. Margins, break-even and target prices, verdicts and the sales rise needed don't depend on the window; it only scales the money totals, so the tool reports GCBM both per week and over the window. The **break-even price** is the shelf price where the unit margin reaches zero, and the **target price** is the lowest shelf price that meets the target margin.

To match a competitor, the retailer would set its shelf price so customers pay the same total as at that competitor, delivery included. The tool compares against the competitor where customers pay least, and gives one of five verdicts:

| Verdict | When | What the tool says |
|---|---|---|
| **Review costs** | The retailer loses money at its current price | The break-even price, and whether customers would still pay more than at the cheapest competitor. If they would, changing the price alone won't fix it. |
| **Already competitive** | Customers already pay no more at the retailer than anywhere else | Keep the price, and flag it if the margin is below target. |
| **Don't match** | Matching would mean a price below break-even, or below the target price | Hold the price, with the margin matching would leave. |
| **Can match** | Matching keeps the margin at or above target | The GCBM lost per week and over the pricing window at current sales, and the minimum rise in weekly sales needed for matching to pay off, as a percentage and in units. |
| **No competitors** | No competitor prices are included for the product | No change suggested. |

## Data

All prices are in pounds sterling and include 20% UK VAT.

- **Shelf prices and delivery charges are real.** They are full (non-sale) list prices for core colourways and standard UK delivery for a single pair, from public pages in December 2026 (see [Sources](#sources)). Prices change and vary by colourway, so treat them as a snapshot. Delivery is the standard non-member rate for a single pair, so it's free where the price already passes a retailer's free-delivery threshold. Mr Porter is left out because it belongs to the same group as Net-a-Porter.
- **Weekly sales, returns, bought-in prices, fulfilment costs and target margins are illustrative.** Retailers don't publish these, so I chose plausible values to show the method. Bought-in prices assume a typical wholesale price of a little under half the shelf price, fulfilment is a flat £6.50 per unit, and one in five pairs is returned.

Columns are matched by name, so they can come in any order. Rates are fractions (0.20 for 20%).

| File | Required columns | Optional columns (default 0) |
|---|---|---|
| `data/retailer_products.csv` | `retailer, product_code, product_name, currency, retail_price, weekly_units, bought_in_price, shipping_cost, vat_rate` | `delivery_charge, returns_rate, target_margin` |
| `data/competitor_prices.csv` | `product_code, competitor, retail_price` | `delivery_charge` |

## Results

```
Pricing window: 12 weeks

NAP001  Birkenstock Arizona suede sandals
  Weekly sales: 150   Returns: 20.0%   Break-even price: £62.30   Target margin: 35.0% (price: £99.62)
  GCBM now: £4,270.00 a week (£51,240.00 over 12 weeks)

  Seller                          Price  Delivery Customer pays  Margin*     GCBM/week*
  Net-a-Porter                  £105.00     £7.00       £112.00    38.1%      £4,270.00
  Birkenstock (brand site)      £105.00     £5.95       £110.95    37.5%      £4,165.00
  Selfridges                    £105.00     £5.95       £110.95    37.5%      £4,165.00
  * Net-a-Porter's margin and GCBM if customers paid the same as at that seller, with weekly sales unchanged.

  Verdict: Can match
  Recommendation: Customers pay £1.05 more at Net-a-Porter than at Birkenstock (brand site), which charges £110.95 including delivery. Matching them means a price of £103.95, keeping the margin at 37.5%, above the 35.0% target. At current sales it would cut GCBM by £105.00 a week (£1,260.00 over 12 weeks), so it pays off only if weekly sales rise by at least 2.5%, about 4 more units a week.

NAP002  adidas Originals Samba OG leather sneakers
  Weekly sales: 230   Returns: 20.0%   Break-even price: £56.30   Target margin: 40.0% (price: £98.50)
  GCBM now: £6,700.67 a week (£80,408.00 over 12 weeks)

  Seller                          Price  Delivery Customer pays  Margin*     GCBM/week*
  Net-a-Porter                  £100.00     £7.00       £107.00    40.8%      £6,700.67
  adidas (brand site)            £95.00     £0.00        £95.00    33.4%      £4,860.67
  JD Sports                      £95.00     £0.00        £95.00    33.4%      £4,860.67
  Selfridges                     £94.99     £5.95       £100.94    37.3%      £5,771.47
  * Net-a-Porter's margin and GCBM if customers paid the same as at that seller, with weekly sales unchanged.

  Verdict: Don't match
  Recommendation: Customers pay £12.00 more at Net-a-Porter than at adidas (brand site), which charges £95.00 including delivery. Matching them means a price of £88.00, which cuts the margin to 33.4%, below the 40.0% target. Hold the price unless the target can flex.
```

Net-a-Porter's £7 delivery charge changes the picture. On the Birkenstock, the shelf price matches everyone at £105, but customers pay £1.05 more in total. Closing that gap keeps the margin above the 35% target and would pay for itself if weekly sales rose by 2.5%, about four more pairs a week, so it's a reasonable match. On the Samba, adidas and JD Sports both deliver for free, so customers pay £12 more at Net-a-Porter. Matching would pull the margin down to 33.4%, below the 40% target, so the advice is to hold.

## How to run

**In the browser:** open the [live demo](https://dho-rae.github.io/ecommerce-pricing-strategy/), or click the Codespaces button above for a ready-made environment with the code already built (you'll need a GitHub account), then type `make run`.

**On your own machine:** you'll need a C++17 compiler such as `g++` or `clang++`.

```bash
make            # build ./pricing_analysis
make run        # run it on the files in data/
make test       # run the checks in tests/
```

To use your own data, pass the two CSV paths and, optionally, the pricing window in weeks:

```bash
./pricing_analysis my_products.csv my_competitor_prices.csv 8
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

- The costs, returns, targets and weekly sales are made up, so the GCBM figures show how the method works, not Net-a-Porter's real margins.
- The tool uses current weekly sales as its baseline and doesn't model demand, stock or seasonality. The uplift figure is a threshold to test against, not a forecast.
- It only compares against the competitor where customers pay least. Returns, discount codes, loyalty schemes and free-delivery thresholds all change what a customer actually pays, and none of them are included.
- Competitor prices are entered by hand or imported as CSV; the tool doesn't collect them. In practice they'd come from a price-monitoring service such as Price2Spy, which is how the pricing check I built at work was fed. A CSV export from such a tool can be imported into the demo once its columns are named to match.
- The CSV reader is deliberately simple. It expects a header row and no commas inside fields.

## What changed in the 2026 rework

- **It builds anywhere.** The original only compiled in Xcode (it was missing a `<limits>` include) and read its data from hard-coded paths on my old laptop.
- **The recommendations hold up.** The original told one product to move to a price that still lost money. It told another to cut its price by 25%, which at constant volume would have more than halved its GCBM.
- **The labels are honest.** Figures labelled "competitor GCBM" were really the retailer's own margin at each competitor's price. The competitor data now holds only a price, and the output says whose GCBM is shown.
- **VAT is handled correctly.** It's now removed from the shelf price (`price ÷ 1.2`), not taken off as a flat 21%.
- **Target margin, delivery and returns.** The original only knew shelf price, VAT and costs. Products can now carry a target margin, reflecting the margin targets I worked to as an analyst, the comparison uses what customers pay including delivery, and returns are costed in.
- **Columns are matched by name.** Input files are read by header, so columns can come in any order and new optional columns don't break old files.
- **Errors are return values, not exceptions.** Parsing reports problems through return values, which keeps the control flow explicit and lets the same code compile for the browser, where the WebAssembly C++ library has no exception support.
- **New:** shared CSV parsing with input validation, a Makefile, tests, automated builds, a live browser demo and real shelf prices.

## Sources

Full-price UK list prices and standard UK delivery charges, checked December 2026:

- Birkenstock Arizona suede: [Net-a-Porter](https://www.net-a-porter.com/en-gb/shop/product/birkenstock/shoes/flat/arizona-suede-sandals/1647597332475042), [Birkenstock UK](https://www.birkenstock.com/gb/arizona-suede-leather/arizona-core-suedeleather-0-eva-u.html), [Selfridges](https://www.selfridges.com/GB/en/product/birkenstock-arizona-two-strap-suede-sandals_R04623016/)
- adidas Samba OG: [Net-a-Porter](https://www.net-a-porter.com/en-gb/shop/product/0400663564923), [adidas UK](https://www.adidas.co.uk/-/B75806.html), [JD Sports](https://www.jdsports.co.uk/product/red-adidas-originals-samba-og-shoes/19692537/), [Selfridges](https://www.selfridges.com/GB/en/product/adidas-samba-og-logo-print-leather-low-top-trainers_R04213117)
- Delivery: Net-a-Porter £7 (shown on its product pages), [Birkenstock UK](https://www.birkenstock.com/gb/shipping/customer-service-shipping/) £5.95, Selfridges £5.95 (shown on its product pages), adidas UK free over £40 ([Tom's Guide](https://www.tomsguide.com/coupons/adidas-uk)), [JD Sports](https://www.jdsports.co.uk/page/faqs/orders-and-delivery/?eq=7) free above its order threshold

## Licence

MIT. See [LICENSE](LICENSE).
