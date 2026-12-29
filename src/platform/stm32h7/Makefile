ifneq ($(abspath $(dir $(lastword $(MAKEFILE_LIST)))),$(CURDIR))
$(error run it from its folder: make -C src/platform/stm32h7 [VEHICLE=src/nighthawk/rocket] [NAMESPACE=nighthawk] [CONSOLE=general] [M7=pyro1] [M4=pyro_co1] [flash|flash-app])
endif

VEHICLE ?= src/nighthawk/rocket
NAMESPACE ?= nighthawk
CONSOLE ?= general

ROOT := ../../..
FOLDER := $(ROOT)/$(patsubst %/,%,$(VEHICLE))
COMPANY := $(patsubst %/,%,$(dir $(FOLDER)))
NAME := $(notdir $(FOLDER))

# Each vehicle's nodes that run on an M7. A build makes the app of every one, or of the one M7 names, and flashes the first's.
rocket_APPS := pyro1 motor1 motor2
ship_APPS := pad1
M7 ?= $(firstword $($(NAME)_APPS))
M4 ?= $(if $(filter pyro1,$(M7)),pyro_co1)
APPS := $(if $(filter file,$(origin M7)),$($(NAME)_APPS),$(M7))

MANIFEST := $(wildcard $(FOLDER)/*_manifest.yaml)
OUT := $(ROOT)/build
GEN := $(OUT)/gen
TREE := $(GEN)/$(NAMESPACE)/$(NAME)
SHARED_TREE := $(TREE)/$(NAMESPACE)
CONTROL := $(OUT)/control
CTRLGEN := $(CONTROL)/ctrlgen
IMG := $(OUT)/stm32h7/$(NAMESPACE)/$(NAME)

CROSS := arm-none-eabi-
CXX := $(CROSS)g++
CC := $(CROSS)gcc
AR := $(CROSS)ar
OBJCOPY := $(CROSS)objcopy
SIZE := $(CROSS)size

COMMON := Fault.cpp Syscalls.cpp Sysmem.cpp Ipc.cpp

# The company's boards of the vehicle's kinds of node, and what they share.
KINDS := $(notdir $(wildcard $(TREE)/nodes/* $(SHARED_TREE)/nodes/*))
BOARDS := $(wildcard boards/$(NAMESPACE)/*.cpp $(KINDS:%=boards/$(NAMESPACE)/%/*.cpp))

# The images a board fetches, by the names the ground serves them under: the app's is its M7's node, which the bootloader names by the board's id.
BOOTLOADER_IMAGE := Bootloader_NucleoH755.img
APP_IMAGE := $(M7).img

# How much flash each has, and where each program is linked to run, as boot/Layout.h has them.
SLOT_SIZE := 0x40000
APP_SIZE := 0x100000
RAM_LINK := -Wl,--defsym=IMAGE_ORIGIN=0x24000000 -Wl,--defsym=IMAGE_LENGTH=0x80000
ROM_LINK := -Wl,--defsym=IMAGE_ORIGIN=0x08000000 -Wl,--defsym=IMAGE_LENGTH=0x1FC00

BEARSSL := $(ROOT)/src/external/BearSSL
CRYPTO :=
PLACE := $(RAM_LINK)

ifeq ($(CORE),m4)
CPU := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
DEFINES := -DCONTROL_CORE_M4
SCRIPT := stm32h755xx_CM4.ld
PLACE :=
PLATFORM := $(COMMON) $(wildcard m4/*.cpp) $(BOARDS)
SHARED :=
else ifeq ($(CORE),bootrom)
CPU := -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard
DEFINES := -DCONTROL_CORE_M7
SCRIPT := stm32h755xx_CM7.ld
PLACE := $(ROM_LINK)
PLATFORM := Rtt.cpp Syscalls.cpp Sysmem.cpp mcu/SystemInit.cpp $(addprefix boot/,bootrom/Main.cpp BootLog.cpp Crypto.cpp NvStore.cpp Trust.cpp)
SHARED :=
CRYPTO := $(sort $(shell find $(BEARSSL)/src -name '*.c'))
else ifeq ($(CORE),bootloader)
CPU := -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard
DEFINES := -DCONTROL_CORE_M7 -DCONTROL_CONSOLE=$(NAMESPACE)::$(CONSOLE) -DBOOTLOADER_IMAGE='"$(BOOTLOADER_IMAGE)"' -DCONTROL_NODE_ID_T=$(NAMESPACE)::node_id_t -I$(SHARED_TREE)
SCRIPT := stm32h755xx_CM7.ld
PLATFORM := $(filter-out Main.cpp,$(wildcard *.cpp mcu/*.cpp)) $(addprefix boot/,bootloader/Main.cpp BootLog.cpp ImageMd5.cpp NvStore.cpp) $(BOARDS)
SHARED := $(wildcard $(ROOT)/src/net/*.cpp $(ROOT)/src/core/*.cpp)
else
CPU := -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard
DEFINES := -DCONTROL_CORE_M7 $(if $(M4),-DCONTROL_M4)
SCRIPT := stm32h755xx_CM7.ld
PLATFORM := $(filter-out Main.cpp,$(wildcard *.cpp mcu/*.cpp)) boot/BootLog.cpp boot/NvStore.cpp $(BOARDS)
SHARED := $(wildcard $(ROOT)/src/net/*.cpp $(ROOT)/src/core/*.cpp)
endif

# An M7 with no program for its M4 does not start it, so it is compiled apart.
OBJ := $(OUT)/obj/stm32h7/$(NAMESPACE)/$(NAME)/$(CORE)$(if $(filter m7,$(CORE)),$(if $(M4),,_alone))

COMPILE = $(CXX) $(CPU) -DCONTROL_STM32H7 $(DEFINES) -D_POSIX_C_SOURCE=200809L -I$(FOLDER) -I$(COMPANY) -I$(ROOT)/src -I. -I$(CONTROL) -I$(TREE) -I$(GEN) $(if $(CRYPTO),-I$(BEARSSL)/inc) -MMD -MP -O2 -g -Wall -Wextra -Wno-psabi -std=c++20 -fno-exceptions -fno-rtti -fno-threadsafe-statics -ffunction-sections -fdata-sections
ASSEMBLE = $(CXX) $(CPU) -x assembler-with-cpp -c
LINK = $(CXX) $(CPU) $(PLACE) -T $(SCRIPT) --specs=nano.specs -u _printf_float -Wl,--gc-sections -Wl,--no-warn-rwx-segments

MAKEFLAGS += --no-builtin-rules
.PHONY: all app model image flash flash-app tests test-image clean FORCE
.SECONDARY:

define record
$(shell mkdir -p $(@D))$(file >$@.new,$(1))
@if cmp -s $@.new $@; then rm $@.new; else mv $@.new $@; fi
endef

all: model
	@for node in $(APPS); do $(MAKE) --no-print-directory app M7=$$node || exit 1; done
	@$(MAKE) --no-print-directory image CORE=bootrom NODE=bootrom
	@$(MAKE) --no-print-directory image CORE=bootloader NODE=bootloader
	@$(MAKE) --no-print-directory $(IMG)/$(BOOTLOADER_IMAGE)

app:
	@$(MAKE) --no-print-directory image CORE=m7 NODE=$(M7)
	@$(if $(M4),$(MAKE) --no-print-directory image CORE=m4 NODE=$(M4),true)
	@$(MAKE) --no-print-directory $(IMG)/$(APP_IMAGE)

# The signed images: the bootloader's for each slot, and the app's with both cores' programs. Every build signs with the test key.
SIGNING := $(wildcard scripts/*.py) $(ROOT)/keys/test.pem $(ROOT)/keys/prod.pub.pem

$(IMG)/$(BOOTLOADER_IMAGE): $(IMG)/bootloader.bin $(SIGNING)
	python3 -B scripts/MakeImage.py --room $(SLOT_SIZE) $@ $<

$(IMG)/$(APP_IMAGE): $(IMG)/$(M7).bin $(if $(M4),$(IMG)/$(M4).bin) $(SIGNING)
	python3 -B scripts/MakeImage.py --room $(APP_SIZE) $@ $(IMG)/$(M7).bin $(if $(M4),$(IMG)/$(M4).bin)

TESTS := $(OUT)/stm32h7/tests

tests:
	@$(MAKE) --no-print-directory test-image CORE=m7 OUT_ELF=drivers_m7
	@$(MAKE) --no-print-directory test-image CORE=m4 OUT_ELF=drivers_m4

flash: all
	scripts/flash.sh $(IMG)/$(APP_IMAGE) $(IMG)/bootrom.bin $(IMG)/$(BOOTLOADER_IMAGE)

flash-app: all
	scripts/flash.sh $(IMG)/$(APP_IMAGE)

clean:
	rm -rf $(OUT)/obj/stm32h7/$(NAMESPACE)/$(NAME) $(IMG) $(OUT)/obj/stm32h7/tests $(TESTS)

MODEL := $(shell find $(COMPANY) -name '*.yaml')

model: $(TREE).stamp

$(CTRLGEN):
	@echo "no ctrlgen in build/control; run ./bootstrap.sh" >&2; exit 1

$(TREE).stamp: $(MODEL) $(CTRLGEN)
	@[ -n "$(MANIFEST)" ] || { echo "no manifest in $(VEHICLE)"; exit 1; }
	cd $(ROOT) && $(abspath $(CTRLGEN)) "$(abspath $(MANIFEST))" -o "$(abspath $(GEN))" -n $(NAMESPACE)
	@touch $@

# The sources are sorted, so the same code links to the same image wherever it is built, and a board does not fetch it again. Of the company's blocks it takes those the vehicle runs.
SOURCES := $(sort $(shell find $(FOLDER)/blocks $(FOLDER)/nodes/*/blocks -name '*.cpp' 2>/dev/null))
COMMON_BLOCKS := $(wildcard $(patsubst $(SHARED_TREE)/%_block.h,$(COMPANY)/%.cpp,$(sort $(shell find $(SHARED_TREE) -name '*_block.h' -not -path '*/instances/*' 2>/dev/null))))
GENERATED := $(sort $(shell find $(TREE) -name '*.cpp' 2>/dev/null))
STARTUP := startup_stm32h755xx.s

LIBRARY := $(SOURCES:$(FOLDER)/%.cpp=$(OBJ)/vehicle/%.o) $(COMMON_BLOCKS:$(COMPANY)/%.cpp=$(OBJ)/company/%.o) $(GENERATED:$(GEN)/%.cpp=$(OBJ)/gen/%.o)
BASE := $(STARTUP:%.s=$(OBJ)/platform/%.o) $(PLATFORM:%.cpp=$(OBJ)/platform/%.o) $(SHARED:$(ROOT)/src/%.cpp=$(OBJ)/src/%.o) $(CRYPTO:$(BEARSSL)/%.c=$(OBJ)/bearssl/%.o)

# A node's image has its main and the vehicle's code; the bootrom and the bootloader are of the platform alone.
PROGRAM := $(BASE) $(if $(filter bootrom bootloader,$(CORE)),,$(OBJ)/main/$(NODE).o $(OBJ)/$(NAMESPACE).a)

TEST_SOURCES := $(wildcard tests/*.cpp) Ipc.cpp Syscalls.cpp Sysmem.cpp $(if $(filter m4,$(CORE)),m4/SystemInit.cpp,mcu/SystemInit.cpp NucleoH755.cpp Net.cpp boot/NvStore.cpp)
TEST_BASE := $(STARTUP:%.s=$(OUT)/obj/stm32h7/tests/$(CORE)/%.o) $(TEST_SOURCES:%.cpp=$(OUT)/obj/stm32h7/tests/$(CORE)/%.o) $(SHARED:$(ROOT)/src/%.cpp=$(OUT)/obj/stm32h7/tests/$(CORE)/src/%.o)
TEST_COMPILE = $(filter-out -I$(FOLDER) -I$(COMPANY) -I$(TREE) -I$(GEN),$(COMPILE))

test-image: $(TESTS)/$(OUT_ELF).elf
	@$(SIZE) $<

$(TESTS)/$(OUT_ELF).elf: $(TEST_BASE) $(SCRIPT)
	@mkdir -p $(@D)
	$(LINK) $(TEST_BASE) -o $@

$(TEST_BASE): Makefile $(CTRLGEN)

$(OUT)/obj/stm32h7/tests/$(CORE)/%.o: %.s
	@mkdir -p $(@D)
	$(ASSEMBLE) $< -o $@

$(OUT)/obj/stm32h7/tests/$(CORE)/%.o: %.cpp
	@mkdir -p $(@D)
	$(TEST_COMPILE) -c $< -o $@

$(OUT)/obj/stm32h7/tests/$(CORE)/src/%.o: $(ROOT)/src/%.cpp
	@mkdir -p $(@D)
	$(TEST_COMPILE) -c $< -o $@

image: $(IMG)/$(NODE).bin $(IMG)/$(NODE).hex
	@$(SIZE) $(IMG)/$(NODE).elf

$(IMG)/$(NODE).elf: $(PROGRAM) $(SCRIPT)
	@$(if $(filter bootrom bootloader,$(CORE)),true,[ -f $(TREE)/$(NODE)/Program.h ]) || { echo "no node $(NODE) in $(NAMESPACE)"; exit 1; }
	@mkdir -p $(@D)
	$(LINK) -Wl,-Map=$(@:.elf=.map) $(PROGRAM) -o $@

$(IMG)/%.bin: $(IMG)/%.elf
	$(OBJCOPY) -O binary $< $@

$(IMG)/%.hex: $(IMG)/%.elf
	$(OBJCOPY) -O ihex $< $@

$(OBJ)/$(NAMESPACE).a: $(LIBRARY)
	@rm -f $@
	$(AR) rcs $@ $(LIBRARY)

$(LIBRARY) $(BASE) $(OBJ)/main/$(NODE).o: Makefile $(OBJ)/compile.flags

$(OBJ)/compile.flags: FORCE
	$(call record,$(COMPILE))

FORCE:

$(OBJ)/main/%.o: Main.cpp
	@mkdir -p $(@D)
	$(COMPILE) -I$(SHARED_TREE) -I$(TREE)/$* -DCONTROL_NODE=$(NAMESPACE)::$* -DCONTROL_NODE_NAME='"$*"' -DCONTROL_CONSOLE=$(NAMESPACE)::$(CONSOLE) -c $< -o $@

$(OBJ)/platform/%.o: %.s
	@mkdir -p $(@D)
	$(ASSEMBLE) $< -o $@

$(OBJ)/platform/%.o: %.cpp
	@mkdir -p $(@D)
	$(COMPILE) -c $< -o $@

$(OBJ)/bearssl/%.o: $(BEARSSL)/%.c
	@mkdir -p $(@D)
	$(CC) $(CPU) -O2 -g -ffunction-sections -fdata-sections -MMD -MP -I$(BEARSSL)/inc -I$(BEARSSL)/src -c $< -o $@

$(OBJ)/src/%.o: $(ROOT)/src/%.cpp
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

-include $(LIBRARY:.o=.d) $(BASE:.o=.d) $(TEST_BASE:.o=.d) $(OBJ)/main/$(NODE).d
