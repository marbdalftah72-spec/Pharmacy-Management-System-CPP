CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Iinclude
LIB_SRC  := src/Medicine.cpp src/Pharmacy.cpp
LIB_OBJ  := $(patsubst src/%.cpp,build/%.o,$(LIB_SRC))

all: build/pharmacy build/tests

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/pharmacy: build/main.o $(LIB_OBJ) | build
	$(CXX) $(CXXFLAGS) $^ -o $@

build/tests: tests/test_pharmacy.cpp $(LIB_OBJ) | build
	$(CXX) $(CXXFLAGS) $^ -o $@

build:
	mkdir -p build

test: build/tests
	./build/tests

run: build/pharmacy
	./build/pharmacy

clean:
	rm -rf build

.PHONY: all test run clean
