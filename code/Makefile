# make            list what you can do
# make ch04       build and run one chapter; images go to out/
# make all        every chapter (takes a while)
# make test       check the mathematics
# QUALITY=0.1 make ch04    a quick, noisy version
# Set OMP_NUM_THREADS=n to use fewer cores

CXX      ?= g++
CXXFLAGS ?= -O3 -march=native -std=c++17 -Wall -Wextra
CXXFLAGS += -fopenmp -fno-math-errno

CHAPTERS := $(sort $(basename $(notdir $(wildcard chapters/*.cpp))))
NAMES    := $(foreach c,$(CHAPTERS),ch$(firstword $(subst _, ,$(c))))

.PHONY: help all test clean $(NAMES)

help:
	@echo "make <chapter> | all | test | clean     (QUALITY=0.1 for a quick look)"
	@echo; printf '  %s\n' $(CHAPTERS)

all: $(NAMES)

define RULE
ch$(firstword $(subst _, ,$(1))): build/$(1) | out
	@echo "== $(1)"; ./build/$(1)
endef
$(foreach c,$(CHAPTERS),$(eval $(call RULE,$(c))))

build/%: chapters/%.cpp $(wildcard pt/*.h) | build
	$(CXX) $(CXXFLAGS) $< -o $@

build/test: tests/test.cpp $(wildcard pt/*.h) | build
	$(CXX) $(CXXFLAGS) $< -o $@

test: build/test | out
	./build/test

build out:
	mkdir -p $@

clean:
	rm -rf build out
