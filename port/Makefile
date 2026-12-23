# Commodore 64 as a Retro-Go SD external core.
#
#   make -C port            build + pack -> port/c64.bin (copy to /cores/ on the card)
#   make -C port clean
#
# The emulation (../third_party/cbm, esp32cbm with patches/cbm-console.patch)
# is built for a C64 with the console's 320 x 240 frame (CBM_FRAME_CROP),
# disks made a track at a time (CBM_LAZY_GCR), cartridges read where the
# firmware maps them (CBM_CART_IN_PLACE) and the datasette (CBM_TAPE,
# ../src/tape.c); c64_main.c is the firmware
# side and c64_heap.c the allocator. Rules: sdk/Makefile, the SDK vendored
# from sylverb/game-and-watch-retro-go-sd external_cores (sdk/SDK_VERSION),
# the same snapshot tic80-retro-go-sd and gmrunner-retro-go-sd ship.

CORE_NAME  := c64
CORE_ENTRY := app_main

CBM := ../third_party/cbm
EMU := ../third_party/esp32emu

# NO_C128=1: the core runs a C64 only; the C128's Z80, MMU and VDC (36 KB
# of code) are left out, and no_c128.c stands in for what the C64's code
# names of them (never called: cbm_init's model is always the C64). The
# RAM_EMU they took is the heap's
NO_C128 ?= 1
NO_C128_OUT := $(if $(filter 1,$(NO_C128)),$(CBM)/c128.c $(CBM)/vdc.c)

CORE_C_SOURCES := \
c64_main.c \
c64_heap.c \
osk.c \
c64_libc.c \
diskspace_cbm.c \
../src/tape.c ../src/state.c \
$(filter-out $(NO_C128_OUT),$(wildcard $(CBM)/*.c)) \
$(EMU)/m6502/m6502.c $(EMU)/m6502/m6502_dbg.c \
$(if $(filter 1,$(NO_C128)),no_c128.c,$(EMU)/z80/z80.c $(EMU)/z80/z80_dbg.c)

CORE_C_INCLUDES = -I$(CBM)/include -I$(CBM) -I$(EMU)/m6502/include -I$(EMU)/z80/include \
-I$(EMU)/emudbg/include -I$(EMU)/diskspace/include

# COVERFLOW and the cheat fields must match the release firmware's layout of
# retro_emulator_file_t (ACTIVE_FILE). The heap is ours (c64_heap.c).
# ITCM: what goes into the 64 KB ITCM the firmware leaves a core
# (c64_itcmN.ld). 1, the default: the chips (VIC, CIAs, SID, the drive, the
# bus) and the resampler, 28.8 KB. 2: the 6502 core soft-inlined
# (M6502_SOFT_INLINE: 45 KB, not 177) and the VIC's drawing -- 184 KB more
# heap, 4-6 % slower. 0: all in RAM_EMU (the SDK's script).
# The console (Edge of Disgrace's demo / Robocop 2, cycles a frame):
#   0  4.92 / 2.11 M   heap 568 KB
#   1  4.93 / 2.10 M   heap 596 KB
#   2  5.23 / 2.20 M   heap 752 KB
#   (heaps as they were with 4 KB blocks and 8 + 24 KB left to the firmware;
#   since: 1 is 676 KB, the ITCM's leftover 34 KB of it)
#   (and a smaller soft core, -finline-limit=20, with the chips: 5.73 / 2.33)
# The instruction cache was not what the time went to: the chips in the
# ITCM ran no faster, and the soft core's calls cost more than its misses.
ITCM ?= 1
ifneq ($(ITCM),0)
CORE_LDSCRIPT := c64_itcm$(ITCM).ld
endif
ifeq ($(ITCM),2)
EXTRA_DEFS += -DM6502_SOFT_INLINE
endif

CORE_C_DEFS := \
-DCOVERFLOW=1 \
-DCHEAT_CODES=1 \
-DMAX_CHEAT_CODES=13 \
-DGW_CORE_BRIDGE_DISABLE_SDK_MALLOC \
-DEMUDBG_OFF \
-DCBM_FRAME_CROP -DCBM_LAZY_GCR -DCBM_CART_IN_PLACE -DCBM_TAPE -DCBM_STATE -DCBM_NO_HOST_DIAG \
-DCBM_SID_EVENTS=2048 -DCBM_EJECT_BEFORE_LOAD -DCBM_IEC_EXACT \
-DCONFIG_Z80_TIMING_TSTATES=1 -DCONFIG_Z80_READ_SPECIAL=1 \
-DNDEBUG \
-std=gnu11 \
$(EXTRA_DEFS)

OPT := -O2

CORE_LDLIBS := -lm

GNW_CORE_SDK := sdk
BUILD_DIR := build

include $(GNW_CORE_SDK)/Makefile

# the objects made again when the flags change (the SDK's rules do not see
# them: a define added to CORE_C_DEFS left the objects that did not change
# as they were)
FLAGS_STAMP := $(BUILD_DIR)/flags
$(shell mkdir -p $(BUILD_DIR); echo '$(CC) $(CFLAGS) $(M6502_INLINE_LIMIT)' | cmp -s - $(FLAGS_STAMP) || echo '$(CC) $(CFLAGS) $(M6502_INLINE_LIMIT)' > $(FLAGS_STAMP))
$(C_OBJECTS) $(BRIDGE_OBJECTS) $(ASM_OBJECTS): $(FLAGS_STAMP)

# M6502_INLINE_LIMIT=N: the 6502 core with -finline-limit=N (EXTRA_DEFS=-DM6502_SOFT_INLINE)
ifneq ($(M6502_INLINE_LIMIT),)
$(BUILD_DIR)/m6502.o: CFLAGS += -finline-limit=$(M6502_INLINE_LIMIT)
endif

PACKED_BIN := c64.bin
PAD_LOGO := assets/pad.png
HEADER_LOGO := assets/header.png
CORE_VERSION ?= $(shell git describe --tags --dirty 2>/dev/null || cat VERSION 2>/dev/null || echo NOTAG)

.PHONY: pack
pack: $(TARGET_BIN) $(PAD_LOGO) $(HEADER_LOGO)
	$(V)$(ECHO) [ PACK CORE ] $(PACKED_BIN)
	$(V)python3 $(GNW_CORE_SDK)/tools/pack_core.py \
		--elf $(TARGET_ELF) --bin $(TARGET_BIN) \
		--system-name "Commodore 64" --dirname c64 \
		--extensions "d64 g64 d71 prg t64 crt tap" \
		--core-name "C64" \
		--version "$(CORE_VERSION)" \
		--pad-logo $(PAD_LOGO) \
		--header-logo $(HEADER_LOGO) \
		--out $(PACKED_BIN)

all: pack

clean::
	$(V)rm -f $(PACKED_BIN)
