# Competitive Pricing Check

A small C++ command-line tool that asks a simple retail question: **if a competitor sells the same product for less, should we match them?**

It reads our own sales and cost data alongside competitors' shelf prices, works out our Gross Contribution Before Marketing (GCBM) at each price point, and gives a recommendation for each product. I built it as the final project for CS231 (Programming with C++) at Boston University in 2023 and reworked it in 2026 to fix the build and the logic behind the recommendations.

## The question behind it

Matching a cheaper competitor lowers the margin on every unit. It is only worth doing if the lower price brings in enough extra sales to make up the difference. The tool doesn't guess how customers will react. It works out the break-even point: **how much would unit sales need to rise before matching pays off?** Whoever owns the decision can then judge whether that rise is realistic.

## How it decides

For each product, GCBM is:

```
GCBM = units sold × (price ÷ (1 + VAT) − bought-in price − shipping cost)
```

Shelf prices include VAT, so VAT is taken off before costs are subtracted. The recommendation then follows these rules:

| Situation | Recommendation |
|---|---|
| We lose money at our current price | Show the break-even price. If that is above every competitor, say the costs need reviewing, because pricing alone won't fix it. |
| We already match or beat the cheapest competitor | Keep the price. |
| Matching the cheapest competitor would push us below break-even | Hold the price. |
| Matching is still profitable per unit | Show how much GCBM we'd lose at current volume and the minimum rise in unit sales needed to make matching worthwhile. |

## Data

Prices are in pounds sterling and include 20% UK VAT.

- **Shelf prices are real.** They are full (non-sale) list prices for the core colourways, taken from the public UK product pages of Net-a-Porter, Birkenstock, adidas, JD Sports and Selfridges in December 2026. Prices change and vary by colourway, so treat them as a snapshot. Mr Porter is left out because it belongs to the same group as Net-a-Porter.
- **Units sold, bought-in prices and shipping costs are illustrative.** Retailers don't publish these, so I picked plausible values to show how the tool works. Bought-in prices assume a typical wholesale price of a bit under half the shelf price, and shipping is a flat £6.50 per unit.

| File | Columns |
|---|---|
| `data/company_products.csv` | `product_code, product_name, currency, retail_price, units_sold, bought_in_price, shipping_cost, vat_rate` |
| `data/competitor_prices.csv` | `product_code, competitor, retail_price` |

## Results

```
NAP001  Birkenstock Arizona suede sandals
  Units sold: 2000   Break-even price: £65.40

  Seller                         Price       Our GCBM*
  Net-a-Porter (us)           £105.00     £66,000.00
  Birkenstock (brand site)    £105.00     £66,000.00
  Selfridges                  £105.00     £66,000.00
  * GCBM we would make at that price, with volume unchanged.

  Recommendation: keep the price. We already match or beat the cheapest competitor (Birkenstock (brand site), £105.00).

NAP002  adidas Originals Samba OG leather sneakers
  Units sold: 3000   Break-even price: £59.40

  Seller                         Price       Our GCBM*
  Net-a-Porter (us)           £100.00    £101,500.00
  adidas (brand site)          £95.00     £89,000.00
  JD Sports                    £95.00     £89,000.00
  Selfridges                   £94.99     £88,975.00
  * GCBM we would make at that price, with volume unchanged.

  Recommendation: we are £5.01 above the cheapest competitor (Selfridges, £94.99). Matching them would cut GCBM by £12,525.00 at current volume, so it only pays off if unit sales rise by at least 14.1%. Hold the price unless there is evidence of that much demand.
```

The Birkenstock is priced the same everywhere, which is what you'd expect from a brand that keeps a tight grip on its retail prices. Net-a-Porter charges £5 more than everyone else for the Samba. Dropping to match would only pay off if it brought in roughly one extra sale for every seven it already makes.

## How to run

You need a C++17 compiler such as `g++` or `clang++`.

```bash
make            # builds ./pricing_analysis
make run        # runs it on the files in data/
```

To use your own data, pass the two CSV paths:

```bash
./pricing_analysis my_products.csv my_competitor_prices.csv
```

The program stops with a clear message (file, line and column) if a file is missing or a value isn't a number.

## Project structure

```
src/
  main.cpp             reads the data, prints the table and recommendation
  productData.*        our product: costs, GCBM, break-even price
  competitorPrice.*    a competitor's shelf price for one of our products
  csv.*                CSV line splitting and number parsing
data/                  input files
Makefile
```

## Limitations

- Costs and volumes are made up, so the GCBM figures show how the method works rather than Net-a-Porter's real margins.
- The tool assumes current volume as the baseline and doesn't model demand. The uplift figure is a threshold to test against, not a forecast.
- It only looks at the cheapest competitor. Delivery charges, returns, discount codes and loyalty schemes all affect what a customer actually pays, and none of them are included.
- The CSV reader is deliberately simple: it expects a header row and no commas inside fields.

## What changed in the 2026 rework

The original course submission had problems that I fixed:

- It didn't compile outside Xcode (a missing `<limits>` include) and read its data from hard-coded paths on my old laptop.
- Its recommendations could lose money. It told one product to move to a price that was still loss-making, and told another to cut its price by 25% when, at constant volume, that would more than halve its GCBM.
- The figures labelled "competitor GCBM" were really our own margin at each competitor's price. The competitor class now holds just a price, and the labels say what the numbers are.
- VAT is now removed from the shelf price correctly (`price ÷ 1.2`, rather than knocking a flat 21% off the price).
- Shared CSV parsing, input validation, a Makefile and real shelf prices have been added.
