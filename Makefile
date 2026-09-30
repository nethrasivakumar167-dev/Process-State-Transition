CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2

SRC = main.cpp Process.cpp StateManager.cpp Scheduler.cpp Statistics.cpp Simulation.cpp
TARGET = simulator

all: $(TARGET)

$(TARGET): $(SRC) Process.h StateManager.h Scheduler.h Statistics.h Simulation.h
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all run clean
