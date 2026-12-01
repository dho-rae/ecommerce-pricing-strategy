CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2

SRC = src/main.cpp src/productData.cpp src/competitorPrice.cpp src/csv.cpp

pricing_analysis: $(SRC) src/*.hpp
	$(CXX) $(CXXFLAGS) $(SRC) -o $@

run: pricing_analysis
	./pricing_analysis

clean:
	rm -f pricing_analysis

.PHONY: run clean
