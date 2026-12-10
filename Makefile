# FCP SISSY
#   make          build/sissy (riga di comando)
#   make test     prove del motore
#   make clean

UNAME := $(shell uname)
ifeq ($(UNAME),Darwin)
ARCHS ?= -arch arm64 -arch x86_64
MINOS ?= -mmacosx-version-min=11.0
endif

CXX      ?= clang++
CXXFLAGS := $(ARCHS) $(MINOS) -O2 -Wall -Wextra -std=c++17 -Iengine/include
BUILD    := build

ENGINE_SRC := $(wildcard engine/src/*.cpp)
ENGINE_HDR := $(wildcard engine/include/sissy/*.h)

.PHONY: all test clean presets

all: presets $(BUILD)/sissy

# preset di fabbrica: presets.json -> engine/include/sissy/Presets.h e ui/presets-data.js
presets: engine/include/sissy/Presets.h ui/presets-data.js
engine/include/sissy/Presets.h ui/presets-data.js: presets.json tools/gen-presets.py engine/src/Sissy.cpp
	python3 -I tools/gen-presets.py

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/sissy: tools/sissy.cpp $(ENGINE_SRC) $(ENGINE_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) -o $@ tools/sissy.cpp $(ENGINE_SRC)

$(BUILD)/sissy_test: tests/sissy_test.cpp $(ENGINE_SRC) $(ENGINE_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) -o $@ tests/sissy_test.cpp $(ENGINE_SRC)

test: presets $(BUILD)/sissy_test
	./$(BUILD)/sissy_test

clean:
	rm -rf $(BUILD)

include plugin/plugin.mk
