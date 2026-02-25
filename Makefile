CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2
# No Linux, apenas -lpthread é necessário para threads.
LDFLAGS  := -lpthread

SRC_COMMON := tuplespace.cpp
SRC_SERVER := main.cpp tcp_server.cpp
SRC_TESTS  := tests.cpp

# Binários sem a extensão .exe para o padrão Linux
BIN_SERVER := linda_server
BIN_TESTS  := linda_tests

.PHONY: all server tests clean

all: server tests

server: $(SRC_SERVER) $(SRC_COMMON) main.hpp tcp_server.hpp
	$(CXX) $(CXXFLAGS) $(SRC_SERVER) $(SRC_COMMON) -o $(BIN_SERVER) $(LDFLAGS)

tests: $(SRC_TESTS) $(SRC_COMMON) main.hpp
	$(CXX) $(CXXFLAGS) $(SRC_TESTS) $(SRC_COMMON) -o $(BIN_TESTS) $(LDFLAGS)

clean:
	rm -f $(BIN_SERVER) $(BIN_TESTS)