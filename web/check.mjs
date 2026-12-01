// CI check: runs the WebAssembly build on the sample data and confirms its
// report is identical to the desktop program's output.
// Usage: node web/check.mjs native-output.txt
import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { dirname, join } from "node:path";

const here = dirname(fileURLToPath(import.meta.url));
const root = join(here, "..");
globalThis.fetch = async (name) => ({ arrayBuffer: async () => readFileSync(join(here, name)) });

const { loadPricing } = await import("./pricing.js");
const pricing = await loadPricing("pricing.wasm");
const result = pricing.analyse(
  readFileSync(join(root, "data/retailer_products.csv"), "utf8"),
  readFileSync(join(root, "data/competitor_prices.csv"), "utf8"),
  12,
);
const native = readFileSync(process.argv[2], "utf8");

if (!result.ok || result.text !== native) {
  console.error("Browser build output differs from the desktop build.");
  process.exit(1);
}
console.log("Browser build output matches the desktop build.");
