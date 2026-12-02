CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Iheaders

SRC = $(wildcard src/*.cpp) main.cpp
HDR = $(wildcard headers/*.h)

all: dbms

dbms: $(SRC) $(HDR)
	$(CXX) $(CXXFLAGS) $(SRC) -o dbms

test: dbms
	./test.sh

clean:
	rm -f dbms test.data

.PHONY: all test clean
