CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2

LIB = src/productData.cpp src/competitorPrice.cpp src/csv.cpp src/report.cpp
SRC = src/main.cpp $(LIB)

pricing_analysis: $(SRC) src/*.hpp
	$(CXX) $(CXXFLAGS) $(SRC) -o $@

run: pricing_analysis
	./pricing_analysis

run_tests: tests/test_pricing.cpp $(LIB) src/*.hpp
	$(CXX) $(CXXFLAGS) tests/test_pricing.cpp $(LIB) -o $@

test: run_tests
	./run_tests

# Browser build for the live demo. Needs clang with a wasm32-wasi sysroot
# (on Ubuntu: apt install wasi-libc libc++-18-dev-wasm32 libclang-rt-18-dev-wasm32).
WASM_CXX ?= clang++
WASM_FLAGS = --target=wasm32-wasi -std=c++17 -O2 -fno-exceptions -mexec-model=reactor \
             -Wl,--strip-all

wasm: web/pricing.wasm

web/pricing.wasm: src/web.cpp $(LIB) src/*.hpp
	$(WASM_CXX) $(WASM_FLAGS) src/web.cpp src/cxa_stubs.cpp $(LIB) -o $@

clean:
	rm -f pricing_analysis run_tests

.PHONY: run test wasm clean
