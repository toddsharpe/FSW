ifneq ($(abspath $(dir $(lastword $(MAKEFILE_LIST)))),$(CURDIR))
$(error run it from its folder: make -C src/platform/linux [VEHICLE=src/nighthawk/rocket] [NAMESPACE=nighthawk] [CONSOLE=general] [NODES="fc1 fc_gnc1"])
endif

VEHICLE ?= src/nighthawk/rocket
NAMESPACE ?= nighthawk
CONSOLE ?= general

ROOT := ../../..
FOLDER := $(ROOT)/$(patsubst %/,%,$(VEHICLE))
COMPANY := $(patsubst %/,%,$(dir $(FOLDER)))
NAME := $(notdir $(FOLDER))

# The nodes that run on Linux, of the ship none, and the platform whose boards they get; ../hootl builds every node with its own.
rocket_NODES := fc1 fc_gnc1
NODES ?= $($(NAME)_NODES)
BOARDS ?= linux

MANIFEST := $(wildcard $(FOLDER)/*_manifest.yaml)
OUT := $(ROOT)/build
GEN := $(OUT)/gen
TREE := $(GEN)/$(NAMESPACE)/$(NAME)
SHARED_TREE := $(TREE)/$(NAMESPACE)
CONTROL := $(OUT)/control
CTRLGEN := $(CONTROL)/ctrlgen
OBJ := $(OUT)/obj/linux/$(NAMESPACE)/$(NAME)
EXE := $(OUT)/$(BOARDS)/$(NAMESPACE)/$(NAME)

COMPILE = $(CXX) -I$(FOLDER) -I$(COMPANY) -I$(ROOT)/src -I. -I$(CONTROL) -I$(TREE) -I$(GEN) -MMD -MP -O2 -g -Wall -Wextra -std=c++20 -fno-exceptions -fno-rtti

MAKEFLAGS += --no-builtin-rules
.PRECIOUS: $(OBJ)/main/%.o
.PHONY: all model nodes tests run-tests clean FORCE

define record
$(shell mkdir -p $(@D))$(file >$@.new,$(1))
@if cmp -s $@.new $@; then rm $@.new; else mv $@.new $@; fi
endef

all: model
	@$(MAKE) --no-print-directory nodes

clean:
	rm -rf $(OBJ) $(EXE)

MODEL := $(shell find $(COMPANY) -name '*.yaml')

model: $(TREE).stamp

$(CTRLGEN):
	@echo "no ctrlgen in build/control; run ./bootstrap.sh" >&2; exit 1

$(TREE).stamp: $(MODEL) $(CTRLGEN)
	@[ -n "$(MANIFEST)" ] || { echo "no manifest in $(VEHICLE)"; exit 1; }
	cd $(ROOT) && $(abspath $(CTRLGEN)) "$(abspath $(MANIFEST))" -o "$(abspath $(GEN))" -n $(NAMESPACE)
	@touch $@

SOURCES := $(shell find $(FOLDER)/blocks $(FOLDER)/nodes/*/blocks -name '*.cpp' 2>/dev/null)

# Of the company's blocks, those the vehicle runs, and of its boards, those of the vehicle's kinds of node and what they share.
COMMON_BLOCKS := $(wildcard $(patsubst $(SHARED_TREE)/%_block.h,$(COMPANY)/%.cpp,$(shell find $(SHARED_TREE) -name '*_block.h' -not -path '*/instances/*' 2>/dev/null)))
KINDS := $(notdir $(wildcard $(TREE)/nodes/* $(SHARED_TREE)/nodes/*))
PLATFORM := $(filter-out Main.cpp,$(wildcard *.cpp))
BOARD := $(wildcard ../$(BOARDS)/boards/$(NAMESPACE)/*.cpp $(KINDS:%=../$(BOARDS)/boards/$(NAMESPACE)/%/*.cpp))
GENERATED := $(shell find $(TREE) -name '*.cpp' 2>/dev/null)
ALL_NODES := $(patsubst $(TREE)/%/Program.h,%,$(wildcard $(TREE)/*/Program.h))
OBJECTS := $(SOURCES:$(FOLDER)/%.cpp=$(OBJ)/vehicle/%.o) $(COMMON_BLOCKS:$(COMPANY)/%.cpp=$(OBJ)/company/%.o) $(PLATFORM:%.cpp=$(OBJ)/platform/%.o) $(BOARD:../%.cpp=$(OBJ)/boards/%.o) $(GENERATED:$(GEN)/%.cpp=$(OBJ)/gen/%.o)

nodes: $(NODES:%=$(EXE)/%)
	@[ -z "$(NODES)" ] || for f in $(EXE)/* $(OBJ)/main/*; do case " $(NODES:%=$(EXE)/%) $(ALL_NODES:%=$(OBJ)/main/%.o) $(ALL_NODES:%=$(OBJ)/main/%.d) " in *" $$f "*) ;; *) [ ! -f "$$f" ] || rm -f "$$f" ;; esac; done

# The company's unit tests, each a program that stops at the first check that fails, built with the vehicle's model and run.
TEST_OBJECTS := $(patsubst $(COMPANY)/%.cpp,$(OBJ)/company/%.o,$(wildcard $(COMPANY)/tests/*.cpp))
TESTS := $(TEST_OBJECTS:$(OBJ)/company/%.o=$(EXE)/%)

tests: model
	@$(MAKE) --no-print-directory run-tests

run-tests: $(TESTS)
	@for test in $^; do echo "$${test##*/}"; $$test || exit 1; done

$(EXE)/tests/%: $(OBJ)/company/tests/%.o
	@mkdir -p $(@D)
	$(CXX) $^ -o $@

$(EXE)/%: $(OBJ)/main/%.o $(OBJ)/$(BOARDS).a
	@mkdir -p $(@D)
	$(CXX) $^ -o $@

$(OBJ)/$(BOARDS).a: $(OBJECTS) $(OBJ)/$(BOARDS).list
	@rm -f $@
	$(AR) rcs $@ $(OBJECTS)

$(OBJ)/$(BOARDS).list: FORCE
	$(call record,$(OBJECTS))

$(OBJECTS) $(TEST_OBJECTS) $(NODES:%=$(OBJ)/main/%.o): Makefile $(OBJ)/compile.flags

$(OBJ)/compile.flags: FORCE
	$(call record,$(COMPILE))

FORCE:

$(OBJ)/main/%.o: Main.cpp
	@mkdir -p $(@D)
	$(COMPILE) -I$(SHARED_TREE) -I$(TREE)/$* -DCONTROL_NODE=$(NAMESPACE)::$* -DCONTROL_NODE_ID=$(NAMESPACE)::node_id_t::$* -DCONTROL_NODE_NAME='"$*"' -DCONTROL_CONSOLE=$(NAMESPACE)::$(CONSOLE) -c $< -o $@

$(OBJ)/platform/%.o: %.cpp
	@mkdir -p $(@D)
	$(COMPILE) -c $< -o $@

$(OBJ)/boards/%.o: ../%.cpp
	@mkdir -p $(@D)
	$(COMPILE) -c $< -o $@

$(OBJ)/gen/%.o: $(GEN)/%.cpp
	@mkdir -p $(@D)
	$(COMPILE) -c $< -o $@

$(OBJ)/company/%.o: $(COMPANY)/%.cpp
	@mkdir -p $(@D)
	$(COMPILE) -c $< -o $@

$(OBJ)/vehicle/%.o: $(FOLDER)/%.cpp
	@mkdir -p $(@D)
	$(COMPILE) -c $< -o $@

-include $(OBJECTS:.o=.d) $(TEST_OBJECTS:.o=.d) $(NODES:%=$(OBJ)/main/%.d)
