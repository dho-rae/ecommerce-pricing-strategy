CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2

SRC = src/main.cpp src/productData.cpp src/competitorPrice.cpp src/csv.cpp

pricing_analysis: $(SRC) src/*.hpp
	$(CXX) $(CXXFLAGS) $(SRC) -o $@

LIB = src/productData.cpp src/competitorPrice.cpp src/csv.cpp

run: pricing_analysis
	./pricing_analysis

run_tests: tests/test_pricing.cpp $(LIB) src/*.hpp
	$(CXX) $(CXXFLAGS) tests/test_pricing.cpp $(LIB) -o $@

test: run_tests
	./run_tests

clean:
	rm -f pricing_analysis run_tests

.PHONY: run test clean
