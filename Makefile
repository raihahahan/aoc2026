CXX := g++
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -g

# Usage:
#   make run DAY=2 IN=main     -> builds day-02/main.cpp, runs with day-02/inputs/main.in
#   make run IN=1              -> DAY defaults to the latest day-XX folder
#   make DAY=1                 -> just build (DAY=1, DAY=01 and DAY=day-01 all work)
#   make clean DAY=1           -> remove build/day-01
#   make clean-all             -> remove the whole build/ folder
#   make format                -> clang-format every source file in the repo
#   make today                 -> scaffold today's day-XX (main.cpp, qn.txt, inputs/{test,main}.in)
#   make fetch DAY=5           -> same, for a specific day (re-run after part 1 to get part 2 text)
#   make test / make main      -> shorthand for make run IN=test / IN=main
#   make submit ANS=12345      -> submit for the latest day (part worked out; PART=2 to force)
#   make submit                -> runs main.in and offers the last value it prints

# folders are day-01, day-02, ...; two digits so they sort in order
LATEST_DAY := $(lastword $(sort $(patsubst day-%,%,$(wildcard day-[0-9][0-9]))))
DAY ?= $(LATEST_DAY)
# DAY may be 1, 01 or day-01; awk reads "08" as decimal 8, not octal
DAY_NUM := $(shell awk 'BEGIN { printf "%d", "$(patsubst day-%,%,$(DAY))" + 0 }')
DAY_DIR := day-$(shell awk 'BEGIN { printf "%02d", $(DAY_NUM) }')

SRC := $(DAY_DIR)/main.cpp
BUILD_DIR := build
TARGET := $(BUILD_DIR)/$(DAY_DIR)

IN ?=
INPUT := $(if $(IN),$(DAY_DIR)/inputs/$(IN).in)

.PHONY: all run clean clean-all format today fetch test main submit

all: $(TARGET)

# extra libraries for a day go in day-XX/libs, e.g. "-lz3"
LDLIBS += $(shell cat $(DAY_DIR)/libs 2>/dev/null)

$(TARGET): $(SRC) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDLIBS)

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

today:
	@python3 scripts/fetch.py

fetch:
	@python3 scripts/fetch.py $(if $(filter command line,$(origin DAY)),$(DAY_NUM)) $(if $(FORCE),--force)

test:
	@$(MAKE) --no-print-directory run IN=test

main:
	@$(MAKE) --no-print-directory run IN=main

submit:
	@python3 scripts/submit.py $(DAY_NUM) $(ANS) $(if $(PART),--part $(PART))
