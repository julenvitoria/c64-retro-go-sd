#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Save states (c64_state.c): the core's memory between two frames */

/* the caller's part of a state's header, which must be the same for the
   state to be loaded: the game, and where the flash has its tape or
   cartridge (0: none) */
typedef struct {
    char game[256];
    uint32_t tape, cart;
} c64_state_ext_t;

enum { C64_STATE_OK, C64_STATE_NONE, C64_STATE_DAMAGED, C64_STATE_OTHER_BUILD, C64_STATE_OTHER_GAME };

/* once, at start: the code's CRC; false if this build has no states */
bool c64_state_init(void);
bool c64_state_save(const char *path, const c64_state_ext_t *ext);
/* C64_STATE_OK if the file is a whole state of this build, regions and game */
int c64_state_check(const char *path, const c64_state_ext_t *ext);
/* after a check: the memory as saved (false: a read failed half way, the
   machine is not whole) */
bool c64_state_load(const char *path);
