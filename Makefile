CXX := g++
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -g

# Usage:
#   make run DAY=2 IN=main     -> builds day2/main.cpp, runs with day2/inputs/main.in
#   make run IN=1              -> DAY defaults to the latest dayN folder
#   make DAY=1                 -> just build
#   make clean DAY=1           -> remove build/day1
#   make clean-all             -> remove the whole build/ folder
#   make format                -> clang-format every source file in the repo

LATEST_DAY := $(lastword $(sort $(patsubst day%,%,$(wildcard day[0-9] day[0-9][0-9]))))
DAY ?= $(LATEST_DAY)
DAY_DIR := day$(patsubst day%,%,$(DAY))

SRC := $(DAY_DIR)/main.cpp
BUILD_DIR := build
TARGET := $(BUILD_DIR)/$(DAY_DIR)

IN ?=
INPUT := $(if $(IN),$(DAY_DIR)/inputs/$(IN).in)

.PHONY: all run clean clean-all format

all: $(TARGET)

$(TARGET): $(SRC) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BUILD_DIR):
	mkdir -p $@

run: $(TARGET)
ifneq ($(INPUT),)
	@test -f $(INPUT) || { echo "Input not found: $(INPUT)"; exit 1; }
endif
	./$(TARGET) $(if $(INPUT),< $(INPUT))

clean:
	rm -f $(TARGET)

clean-all:
	rm -rf $(BUILD_DIR)

FORMAT_SRCS := $(shell find . -path ./.git -prune -o -type f \( -name '*.cpp' -o -name '*.hpp' -o -name '*.h' -o -name '*.cc' -o -name '*.cxx' \) -print)

format:
	clang-format -i $(FORMAT_SRCS)
