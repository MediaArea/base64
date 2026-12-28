# SPDX-License-Identifier: 0BSD
# The library is only base64.h, this file is for its tests and benchmarks

CC       ?= cc
CXX      ?= c++
CFLAGS   ?= -O2
CXXFLAGS ?= -O2
WARNINGS  = -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
BENCH_MAX ?= 100000000
SANITIZE  = -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all
B         = build
O         = $(B)/others

.PHONY: test test-sanitize bench bench-others clean

test: | $(B)
	$(CC) -std=c99 $(CFLAGS) $(WARNINGS) test/test.c -o $(B)/test-c99
	$(CXX) -std=c++11 $(CXXFLAGS) $(WARNINGS) -x c++ test/test.c -o $(B)/test-c-as-cpp
	$(CXX) -std=c++11 $(CXXFLAGS) $(WARNINGS) test/test.cpp -o $(B)/test-cpp11
	$(CXX) -std=c++17 $(CXXFLAGS) $(WARNINGS) test/test.cpp -o $(B)/test-cpp17
	$(B)/test-c99
	$(B)/test-c-as-cpp
	$(B)/test-cpp11
	$(B)/test-cpp17

test-sanitize: | $(B)
	$(CC) -std=c99 $(SANITIZE) test/test.c -o $(B)/test-c-sanitize
	$(CXX) -std=c++11 $(SANITIZE) test/test.cpp -o $(B)/test-cpp-sanitize
	$(B)/test-c-sanitize
	$(B)/test-cpp-sanitize

bench: | $(B)
	$(CXX) -std=c++17 $(CXXFLAGS) bench/bench.cpp -o $(B)/bench
	$(B)/bench $(BENCH_MAX)

# Comparison with other libraries, downloaded in the build directory (OpenSSL must be installed)
bench-others: $(O)/ready
	$(CXX) -std=c++17 $(CXXFLAGS) -DBENCH_OTHERS -I$(O) bench/bench.cpp $(O)/cpp-base64.o $(O)/modp_b64.o $(O)/aklomp/lib/libbase64.o -lcrypto -o $(B)/bench-others
	CXX="$(CXX)" CXXFLAGS="$(CXXFLAGS)" sh bench/size.sh $(O) > $(B)/sizes.txt
	$(B)/bench-others $(BENCH_MAX) $(B)/sizes.txt

$(O)/ready: bench/get-others.sh | $(B)
	CC="$(CC)" CXX="$(CXX)" CFLAGS="$(CFLAGS)" CXXFLAGS="$(CXXFLAGS)" sh bench/get-others.sh $(O)
	touch $@

$(B):
	mkdir -p $(B)

clean:
	rm -rf $(B)
