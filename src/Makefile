# Makefile - Linux System Administration and Process Management Toolkit
CXX      = g++
CXXFLAGS = -Wall -Wextra -std=c++17

all: toolkit helper

toolkit: main.cpp
	$(CXX) $(CXXFLAGS) -o toolkit main.cpp

helper: helper.cpp
	$(CXX) $(CXXFLAGS) -o helper helper.cpp

run: all
	./toolkit

clean:
	rm -f toolkit helper

.PHONY: all run clean
