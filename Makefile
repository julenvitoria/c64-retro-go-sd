# c64-retro-go-sd: the PC side.
#
#   make             build/cbm_host: the emulation on the PC, without a window
#                    (esp32cbm's desktop runner: third_party/cbm/host/host_main.c)
#   make CROP=1      the same as the console builds it: its 320 x 240 frame
#                    (CBM_FRAME_CROP), cartridges read in place (CBM_CART_IN_PLACE),
#                    disks made a track at a time (CBM_LAZY_GCR), the
#                    datasette (CBM_TAPE: CBM_TAPE=file.tap, script "tape play")
#   make runners     both runners (the PC builds), without the tests
#   make test        both runners, then tests/speed_test.c (the pause menu's
#                    Speed), tests/sid_test.c (the sound chip's filter) and
#                    tests/regress.py: the console's build against
#                    esp32cbm's, screens and disks, states. It needs your own
#                    ROMs in build/roms (c64basic.rom, c64kernal.rom,
#                    c64chargen.rom, 1541.rom; or C64_ROMS=folder): none are
#                    kept or fetched here (tools/check_roms.py checks them)
#   make clean
#
# The console core is built by port/Makefile (make -C port).

CC ?= gcc
BUILD ?= build
M32 ?= 0
CROP ?= 0
ARCH := $(if $(filter 1,$(M32)),-m32)

CBM := third_party/cbm
EMU := third_party/esp32emu

SRC := $(wildcard $(CBM)/*.c) $(CBM)/host/host_main.c src/tape.c src/state.c \
       $(EMU)/m6502/m6502.c $(EMU)/m6502/m6502_dbg.c $(EMU)/z80/z80.c $(EMU)/z80/z80_dbg.c \
       $(EMU)/emudbg/emudbg.c $(EMU)/emudbg/emudbg_posix.c $(EMU)/diskspace/cbm.c

DEFS := -DZ80_HOST_HOOK -DM6502_HOST_HOOK -DCONFIG_Z80_TIMING_TSTATES=1 -DCONFIG_Z80_READ_SPECIAL=1
DEFS += $(if $(filter 1,$(CROP)),-DCBM_FRAME_CROP -DCBM_CART_IN_PLACE -DCBM_LAZY_GCR -DCBM_TAPE -DCBM_STATE -DCBM_SID_EVENTS=2048 -DCBM_EJECT_BEFORE_LOAD -DCBM_IEC_EXACT)
INC := -I$(CBM)/include -I$(CBM) -I$(EMU)/z80/include -I$(EMU)/m6502/include -I$(EMU)/emudbg/include \
       -I$(EMU)/diskspace/include

CFLAGS ?= -O2 -g
ALL_CFLAGS := $(ARCH) $(CFLAGS) -Wall -Wno-unused-parameter $(DEFS) $(INC)

OBJ := $(patsubst %.c,$(BUILD)/obj/%.o,$(SRC))

all: $(BUILD)/cbm_host

FLAGS_STAMP := $(BUILD)/obj/flags
$(shell mkdir -p $(BUILD)/obj; echo '$(CC) $(ALL_CFLAGS)' | cmp -s - $(FLAGS_STAMP) || echo '$(CC) $(ALL_CFLAGS)' > $(FLAGS_STAMP))

$(BUILD)/cbm_host: $(OBJ)
	$(CC) $(ARCH) $(OBJ) -lm -lpthread -o $@

$(BUILD)/obj/%.o: %.c $(FLAGS_STAMP)
	@mkdir -p $(dir $@)
	$(CC) $(ALL_CFLAGS) -MMD -MP -c $< -o $@

-include $(OBJ:.o=.d)

runners:
	$(MAKE) BUILD=build
	$(MAKE) CROP=1 BUILD=build/crop

$(BUILD)/speed_test: tests/speed_test.c port/speed.h
	$(CC) -O2 -Wall -Wextra -Iport $< -lm -o $@

$(BUILD)/sid_test: tests/sid_test.c $(CBM)/sid.c $(CBM)/cbm_internal.h
	$(CC) -O2 -Wall -Wno-unused-parameter $(DEFS) $(INC) $< -lm -o $@

test: runners $(BUILD)/speed_test $(BUILD)/sid_test
	$(BUILD)/speed_test > $(BUILD)/speed_test.txt || { grep BAD $(BUILD)/speed_test.txt; exit 1; }
	$(BUILD)/sid_test
	python3 tests/regress.py

clean:
	rm -rf $(BUILD)/obj $(BUILD)/cbm_host $(BUILD)/crop $(BUILD)/speed_test $(BUILD)/speed_test.txt $(BUILD)/sid_test

.PHONY: all runners test clean
