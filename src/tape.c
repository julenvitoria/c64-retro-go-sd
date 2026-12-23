/* The datasette (CBM_TAPE): a .TAP image played into the C64 as the 1530
   does it.

   A .TAP is the tape as pulses: after its 20-byte header ("C64-TAPE-RAW",
   version, platform, video, size), one byte a pulse, the cycles from one
   falling edge of the read line to the next divided by 8; a zero is a
   pulse too long for a byte -- version 0 says no more (taken here as 256 x
   8 cycles), versions 1 and 2 give its cycles in the next three bytes.

   The C64 reads the line on CIA 1's FLAG input: each falling edge sets
   FLAG in its interrupt register at the cycle it comes. The tape moves
   only while the 6510's port runs the motor (bit 5, cbm.c) and PLAY is
   down (which the port's bit 4 reads, low); stopped, it keeps how far into
   the pulse it was. Each edge is an event of the emulation's own loop
   (tape_next()), so a loader sees them at their exact cycles: the KERNAL's
   and the turbo loaders alike.

   Not the 1530's motor spinning up and down, nor writing (SAVE). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cbm_internal.h"

#ifdef CBM_TAPE

#define HEADER  20

static struct {
    const uint8_t *data;                /* the image; NULL: no tape */
    uint32_t size;
    uint8_t *owned;                     /* read by cbm_tape_insert() */
    uint8_t version;
    uint32_t pos;                       /* the next pulse's byte */
    bool play;                          /* PLAY down */
    bool motor;
    uint64_t next;                      /* the next edge's cycle; UINT64_MAX: none */
    uint32_t left;                      /* cycles of the pulse left when the tape stopped */
    char path[256];
} t = { .next = UINT64_MAX };

/* the next pulse's cycles; 0 at the end of the tape */
static uint32_t pulse(void)
{
    if (t.pos >= t.size) {
        return 0;
    }
    uint8_t b = t.data[t.pos++];
    if (b) {
        return b * 8u;
    }
    if (t.version == 0 || t.pos + 3 > t.size) {
        return 256 * 8u;
    }
    uint32_t c = t.data[t.pos] | (t.data[t.pos + 1] << 8) | ((uint32_t)t.data[t.pos + 2] << 16);
    t.pos += 3;
    return c ? c : 256 * 8u;
}

static bool moving(void)
{
    return t.data && t.play && t.motor;
}

/* the tape starts or stops moving at now */
static void moved(uint64_t now)
{
    if (moving() && t.next == UINT64_MAX) {
        uint32_t p = t.left ? t.left : pulse();
        t.left = 0;
        t.next = p ? now + p : UINT64_MAX;
    } else if (!moving() && t.next != UINT64_MAX) {
        t.left = t.next > now ? (uint32_t)(t.next - now) : 0;
        t.next = UINT64_MAX;
    }
}

bool tape_sense(void)
{
    return t.data && t.play;
}

void tape_motor(bool on, uint64_t now)
{
    if (on != t.motor) {
        t.motor = on;
        moved(now);
    }
}

uint64_t tape_next(void)
{
    return t.next;
}

void tape_run(uint64_t now)
{
    while (t.next <= now) {
        cia_flag_in(&cbm.cia1, t.next);
        uint32_t p = pulse();
        t.next = p ? t.next + p : UINT64_MAX;
    }
}

/* ---- The API (cbm.h) ---- */

bool cbm_tape_insert_image(const uint8_t *file, uint32_t size, const char *path)
{
    if (size < HEADER || memcmp(file, "C64-TAPE-RAW", 12) != 0) {
        return false;
    }
    if (file != t.owned) {
        free(t.owned);
        t.owned = NULL;
    }
    uint32_t n = file[16] | (file[17] << 8) | ((uint32_t)file[18] << 16) | ((uint32_t)file[19] << 24);
    t.data = file + HEADER;
    t.size = n && n <= size - HEADER ? n : size - HEADER;
    t.version = file[12];
    t.pos = 0;
    t.left = 0;
    t.next = UINT64_MAX;
    t.play = false;
    snprintf(t.path, sizeof(t.path), "%s", path ? path : "");
    cbm_tape_changed();
    return true;
}

bool cbm_tape_insert(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *file = size >= HEADER && size <= 16 * 1024 * 1024 ? cbm_malloc(size) : NULL;
    bool ok = file && fread(file, 1, size, f) == (size_t)size;
    fclose(f);
    if (!ok) {
        free(file);
        return false;
    }
    free(t.owned);
    t.owned = file;
    if (!cbm_tape_insert_image(file, (uint32_t)size, path)) {
        free(t.owned);
        t.owned = NULL;
        return false;
    }
    return true;
}

void cbm_tape_eject(void)
{
    free(t.owned);
    t.owned = NULL;
    t.data = NULL;
    t.play = false;
    t.next = UINT64_MAX;
    t.path[0] = 0;
    cbm_tape_changed();
}

void cbm_tape_play(bool down)
{
    if (t.data && down != t.play) {
        t.play = down;
        moved(cbm.clock);
        cbm_tape_changed();
    }
}

void cbm_tape_rewind(void)
{
    t.pos = 0;
    t.left = 0;
    if (t.next != UINT64_MAX) {
        uint32_t p = pulse();
        t.next = p ? cbm.clock + p : UINT64_MAX;
    }
}

void cbm_tape_status(cbm_tape_status_t *s)
{
    s->present = t.data != NULL;
    s->play = t.play;
    s->motor = t.motor;
    s->moving = t.next != UINT64_MAX;
    s->pos = t.pos;
    s->size = t.size;
}

#ifdef CBM_STATE
/* Its image is the session's: the same tape, in where the state goes */
void tape_state(cbm_state_t *s)
{
    uint32_t size = t.data ? t.size : 0;
    STATE(s, size);
    if (size != (t.data ? t.size : 0)) {
        state_fail(s);
    }
    STATE(s, t.pos);
    STATE(s, t.play);
    STATE(s, t.motor);
    STATE(s, t.next);
    STATE(s, t.left);
}
#endif

#endif /* CBM_TAPE */
