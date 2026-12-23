CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
INC      = include/dsa/*.hpp

all: engine gen_data test_all run_bench

engine: src/main.cpp $(INC)
	$(CXX) $(CXXFLAGS) -o $@ $<
gen_data: tools/gen_data.cpp include/dsa/util.hpp
	$(CXX) $(CXXFLAGS) -o $@ $<
test_all: tests/test_all.cpp $(INC)
	$(CXX) $(CXXFLAGS) -o $@ $<
run_bench: bench/bench.cpp $(INC)
	$(CXX) $(CXXFLAGS) -o $@ $<

data: gen_data
	./gen_data data/pakistan_districts_synthetic.csv
test: test_all
	./test_all
run: engine
	./engine data/pakistan_districts_synthetic.csv
benchmark: run_bench
	./run_bench results
clean:
	rm -f engine gen_data test_all run_bench
.PHONY: all data test run benchmark clean
