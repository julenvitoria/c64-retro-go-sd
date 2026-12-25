/* Commodore 64 on the Game & Watch: the Retro-Go SD external core.

   The firmware loads this core into RAM_EMU and calls app_main(); the game
   is the selected file in /roms/c64: a disk (.d64 .g64 .d71, drive 8, then
   LOAD"*",8,1 and RUN typed), a program (.prg .t64, put in memory as LOAD
   would, then RUN), a cartridge (.crt, which starts itself: read where
   the firmware maps the file from its flash, not copied) or a tape (.tap,
   from the flash too: LOAD typed and PLAY pressed, then RUN). The C64's
   ROMs come from /bios/c64 (see README: they are not part of this core).

   Screen: the VIC-II draws its 320 x 240 middle (the 320 x 200 and 20 lines
   of border above and below: CBM_FRAME_CROP) straight into the LCD's back
   buffer as the raster goes, a line only when it differs from what that
   buffer holds (cbm_frame_target: each buffer keeps its own line hashes).
   Whatever else draws into a buffer (the pause menu, the volume bar) makes
   it forget them (cbm_frame_forget).
   Sound: the SID at 30789 Hz (32 cycles a sample), resampled to 31200 Hz,
   the firmware's nearest rate, into a ring its DMA interrupt plays from.
   The panel refreshes at the PAL C64's 50.125 Hz and each frame waits for
   its swap, which paces the loop at the C64's own rate; the resampler's
   stretch follows the ring.
   Disks the game writes to are written back to the card when the drive has
   been quiet for a few seconds, and on leaving. */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#include "common.h"
#include "gw_lcd.h"
#include "gw_audio.h"
#include "rom_manager.h"
#include "odroid_system.h"
#include "odroid_overlay.h"
#include "odroid_settings.h"
#include "odroid_sdcard.h"
#include "gw_malloc.h"
#include "gw_core_bridge.h"

#include "cbm.h"
#include "c64_heap.h"
#include "osk.h"
#include "speed.h"
#include "ff.h"

#define APP_ID          1           /* APPID_CORE */
#define SAMPLE_RATE     31200
#define FRAME_HZ        50
#define FRAME_SAMPLES   (SAMPLE_RATE / FRAME_HZ)
#define LCD_W           GW_LCD_WIDTH
#define LCD_H           GW_LCD_HEIGHT
/* What the heap leaves the firmware while a game runs. RAM_EMU: nothing of
   the firmware's takes from it then (its ram_malloc is the launcher's: the
   covers, the lists); 1 KB to spare. AHB, the firmware's own malloc: the
   flash cache's table (4 KB, made when a cartridge or tape is cached), the
   save slots' list, the files it opens (a FILE and its 1 KB buffer); 12 KB
   covers them (TIC-80's measure, 8d1b900). Both were guesses at 8 and 24 */
#define RAM_RESERVE     (1 * 1024)
#define AHB_LEAVE       (12 * 1024)
#define DTCM_HEAP_MAX   (128 * 1024)
#define AHB_HEAP_MAX    (96 * 1024)
#define ROM_DIR         "/bios/c64"

#if CBM_FRAME_W != 320 || CBM_FRAME_H != 240
#error "the core draws a 320 x 240 frame (CBM_FRAME_CROP)"
#endif

/* Read by a probe (probe.py --watch): how far start-up got, frames run */
volatile uint32_t c64_stage, c64_frames;
volatile uint32_t c64_states_loaded;            /* (for a probe) save states loaded */
volatile uint32_t c64_state_ms_save, c64_state_ms_load; /* (for a probe) the last save's and load's ms */
volatile uint32_t c64_state_probe;              /* (a probe writes it) 1: save, 2: load, 3: save and load 250 frames on */
#define PROBE_STATE "/data/c64/probe.sav"
volatile uint32_t c64_heap_size, c64_heap_used, c64_heap_peak;
volatile uint32_t c64_cyc_mean, c64_cyc_max;    /* DWT cycles of a frame's emulation, last 64 frames */
volatile uint32_t c64_snd_under;                /* samples the DMA found the ring without */
volatile uint32_t c64_autostart;                /* the autostart's step (AUTO_*) */
volatile uint32_t c64_fast_frames;              /* frames run beyond the shown ones (fast disk, fast tape, a Speed over 1x) */
enum { ST_ENTRY = 1, ST_HEAP, ST_ROMS, ST_INIT, ST_LOADED, ST_RUNNING, ST_FAILED = 0xDEAD };

static void fail(const char *what, const char *detail);
uint32_t get_SystemCoreClock(void);         /* the firmware's (gw_core_bridge) */
static void dma_watch(uint32_t before);
static void sound_at_vblank(void);

/* ------------------------------------------------------------------- video */

static uint16_t *buffers[CBM_FRAME_SLOTS];  /* the LCD's buffers, as met */
static bool forget[CBM_FRAME_SLOTS];        /* drawn over since the VIC drew it */
static bool again[CBM_FRAME_SLOTS];         /* perhaps: written whole, not a change of the picture */
static uint16_t *drawn;                     /* the buffer the last frame went into */

static int slot_of(uint16_t *fb)
{
    for (int i = 0; i < CBM_FRAME_SLOTS; i++) {
        if (buffers[i] == fb) return i;
        if (!buffers[i]) {
            buffers[i] = fb;
            forget[i] = true;
            return i;
        }
    }
    return 0;
}

static bool wait_swap(void)                 /* there was one to wait for: it is the vblank */
{
    uint32_t t0 = HAL_GetTick();
    bool waited = false;
    while (lcd_is_swap_pending()) {
        waited = true;
        wdog_refresh();
        if (HAL_GetTick() - t0 >= 100) break;
        uint32_t d = dma_counter;
        cpumon_sleep();
        dma_watch(d);
    }
    return waited;
}

/* the next frame into the back buffer, once a pending swap is done (until
   the vblank the buffer is still on the glass) */
static bool frame_begin(void)
{
    bool vblank = wait_swap();
    sound_at_vblank();
    uint16_t *fb = lcd_get_active_buffer();
    int s = slot_of(fb);
    if (forget[s]) cbm_frame_forget(s);
    else if (again[s]) cbm_frame_forget_lines(s, 0, LCD_H);
    forget[s] = again[s] = false;
    cbm_frame_target(fb, s);
    return vblank;
}

/* the in-game overlay over the frame: while the volume or brightness bar
   shows, that buffer's lines are not what the VIC drew. The FPS counter and
   the low battery warning can't be seen from here (the firmware does not
   export the setting): each buffer is drawn whole every two seconds, which
   clears what they leave when they go (a load at a still picture goes on) */
#define REFRESH_FRAMES  (2 * FRAME_HZ)

static void draw_load_icon(uint16_t *fb);

static void frame_end(void)
{
    uint16_t *fb = lcd_get_active_buffer();
    drawn = fb;
    draw_load_icon(fb);
    if (common_emu_state.overlay != INGAME_OVERLAY_NONE) forget[slot_of(fb)] = true;
    if (osk_draw(fb)) forget[slot_of(fb)] = true;   /* the keyboard, the disk menu, a notice */
    common_ingame_overlay();
    lcd_swap();
    static uint32_t n;
    if (++n % REFRESH_FRAMES < CBM_FRAME_SLOTS) again[n % REFRESH_FRAMES] = true;
}

/* The picture under the pause menu. Each time the menu draws itself it clears
   the back buffer, asks for the picture there, darkens it and draws over it:
   from its second turn on neither buffer has the picture (it was black
   behind the menu, and in the preview of a state saved from it). So the
   first turn, with the last frame still whole in its buffer, keeps a copy,
   let go when the menu closes: 4 bits a pixel and the 16 first colours met
   (the VIC has 16; the on-screen keyboard and the volume bar add a few: past
   16, the nearest), in blocks of 2.5 KB, as the heap may be in pieces */
#define KEPT_LINES  16
#define KEPT_BLOCKS (LCD_H / KEPT_LINES)
#define KEPT_BYTES  (KEPT_LINES * LCD_W / 2)
_Static_assert(LCD_H % KEPT_LINES == 0, "whole blocks");
static uint8_t *kept[KEPT_BLOCKS];
static uint16_t kept_colour[16];
volatile uint32_t c64_kept, c64_not_kept;   /* (for a probe) pictures kept, and those there was no memory for */

static void picture_let_go(void)
{
    for (int i = 0; i < KEPT_BLOCKS; i++) {
        free(kept[i]);
        kept[i] = NULL;
    }
}

static int kept_index(uint16_t c, int *colours)
{
    int best = 0, least = INT32_MAX;
    for (int i = 0; i < *colours; i++) {
        int r = (c >> 11) - (kept_colour[i] >> 11), b = (c & 31) - (kept_colour[i] & 31);
        int g = ((c >> 5 & 63) - (kept_colour[i] >> 5 & 63)) / 2, d = r * r + g * g + b * b;
        if (kept_colour[i] == c) return i;
        if (d < least) {
            least = d;
            best = i;
        }
    }
    if (*colours == 16) return best;
    kept_colour[*colours] = c;
    return (*colours)++;
}

static bool picture_keep(void)
{
    if (kept[0]) return true;
    if (!drawn) return false;
    for (int i = 0; i < KEPT_BLOCKS; i++) {
        if ((kept[i] = malloc(KEPT_BYTES))) continue;
        picture_let_go();
        c64_not_kept++;
        return false;
    }
    const uint16_t *p = drawn;
    int colours = 0, index = kept_index(*p, &colours);
    uint16_t last = *p;
    for (int i = 0; i < KEPT_BLOCKS; i++) {
        for (int k = 0; k < KEPT_BYTES; k++) {
            if (*p != last) index = kept_index(last = *p, &colours);
            int high = index;
            p++;
            if (*p != last) index = kept_index(last = *p, &colours);
            p++;
            kept[i][k] = (uint8_t)(high << 4 | index);
        }
    }
    c64_kept++;
    return true;
}

/* the pause menu repaints over the last frame: put it in the back buffer;
   both buffers are drawn over */
static void repaint(void)
{
    uint16_t *fb = lcd_get_active_buffer();
    if (picture_keep()) {
        for (int i = 0; i < KEPT_BLOCKS; i++) {
            for (int k = 0; k < KEPT_BYTES; k++) {
                *fb++ = kept_colour[kept[i][k] >> 4];
                *fb++ = kept_colour[kept[i][k] & 15];
            }
        }
    } else if (drawn && drawn != fb) {
        memcpy(fb, drawn, LCD_W * LCD_H * sizeof(uint16_t));
    }
    for (int i = 0; i < CBM_FRAME_SLOTS; i++) forget[i] = true;
}

static void *screenshot(void)
{
    repaint();
    return lcd_get_active_buffer();
}

/* ------------------------------------------------------------------- sound */

#define RING 4096                           /* samples, a power of two: 131 ms */
#define DMA_HALF (FRAME_SAMPLES / 2)        /* samples a DMA interrupt takes: 10 ms */
static int16_t ring[RING];
static volatile uint16_t ring_head, ring_tail;
static uint32_t snd_edges;
static uint16_t snd_tail;
static int snd_level;                       /* ring_level() at the last vblank */
volatile int32_t c64_snd_level;             /* (for a probe) the same */

static int ring_fill(void) { return (ring_head - ring_tail) & (RING - 1); }

/* The DMA's interrupt takes a half (DMA_HALF samples) from the ring at a
   time, so the ring's fill drops a whole half at each. Read at the same
   point of every frame, it then also says where that point fell between two
   interrupts: a sawtooth a half high, which the panel's refresh and the
   sound's slowly slide through, and which the pitch control followed (the
   console's: stuck at its 2 % from that). The interrupt is what wakes the
   loop's waits from their WFI, so it is timed there to some microseconds;
   from the last one timed and the cycles between two, the part of the half
   playing that has gone is known, and the fill less that part is smooth. */
static uint32_t edge_n, edge_t;             /* the last interrupt timed: its dma_counter, its DWT cycle */
static uint32_t edge_p;                     /* DWT cycles from one interrupt to the next */
static bool edge_seen;
volatile uint32_t c64_edge_p;               /* (for a probe) the same */

static void dma_watch(uint32_t before)      /* after a sleep begun at dma_counter == before */
{
    uint32_t d = dma_counter;
    if (d != before + 1) return;            /* none in the sleep, or more than one */
    uint32_t t = common_emu_get_dwt_cycles();
    if (edge_seen && d - edge_n <= 64) {
        uint32_t p = (t - edge_t) / (d - edge_n);
        uint32_t nominal = get_SystemCoreClock() / (SAMPLE_RATE / DMA_HALF);
        if (p > nominal - nominal / 32 && p < nominal + nominal / 32)
            edge_p = edge_p ? (uint32_t)((int32_t)edge_p + (int32_t)(p - edge_p) / 8) : p;
    }
    edge_n = d;
    edge_t = t;
    edge_seen = true;
    c64_edge_p = edge_p;
}

/* the samples queued less the part of the half playing that has gone: 0
   is the moment the DMA would find the ring short */
static int ring_level(void)
{
    uint32_t d, t;
    int fill;
    do {
        d = dma_counter;
        fill = ring_fill();
        t = common_emu_get_dwt_cycles();
    } while (d != dma_counter);
    if (!edge_seen || !edge_p || d - edge_n > 200) return fill - DMA_HALF / 2;
    int32_t s = (int32_t)(t - edge_t - (d - edge_n) * edge_p);
    if (s < 0) s = 0;
    if ((uint32_t)s > edge_p) s = (int32_t)edge_p;
    return fill - (int)((uint64_t)(uint32_t)s * DMA_HALF / edge_p);
}

/* The SID's samples (30789 a second, 614.25 a C64 frame) at the firmware's
   31200 -- 31,176 as the SAI's clock comes out -- each output sample
   interpolated between the two input samples around it. The panel
   refreshes at the PAL C64's 50.125 Hz and the frame's swap waits for it,
   so the loop runs at the C64's own rate and a frame's 614.25 samples are
   stretched to what the DMA plays in a refresh, about 622; the stretch is
   nudged by how full the ring is at the vblank (ring_level(): RS_TARGET
   wanted, a frame's worth off is 1 %), and by that error summed, which
   finds whatever constant difference the two clocks have (it starts where
   the console's settles: RS_ADJ0), at most 2 %. At RS_TARGET the DMA
   still has its samples after a frame whose emulation takes the whole
   20 ms; then the ring holds about 55 ms.
   rs_pos is 16.16: how far the next output sample is past the previous
   input sample; the step the input samples an output sample moves on. */
#define RS_STEP     64512                   /* 614.25 / 624 in 16.16 */
#define RS_TARGET   (FRAME_SAMPLES + FRAME_SAMPLES / 4)
#define RS_KP       100                     /* the error: a frame's worth, 1 % */
#define RS_KI       1000                    /* the error summed */
#define RS_ADJ_MAX  (RS_STEP / 50)          /* 2 % */
#define RS_ADJ0     (-210)                  /* 50.125 frames a second, 31,176 samples */
static int16_t rs_prev;
static uint32_t rs_pos;
static int32_t rs_acc = RS_ADJ0 * RS_KI;
volatile int32_t c64_rs_adjust;             /* (for a probe) the last frame's nudge */
volatile uint32_t c64_snd_peak;             /* (for a probe) the loudest SID sample of the last 64 frames */
volatile uint32_t c64_snd_reprimed;         /* (for a probe) the times the ring ran dry and was refilled */
#define QUIET_PEAK      1024                /* of 32767: the SID silent, or nearly */
static uint32_t snd_quiet;                  /* the frames on end that it has been */

static void sound_at_vblank(void)
{
    snd_level = ring_level();
    c64_snd_level = snd_level;
}

static void audio_restart(void)
{
    common_emu_state.frame_time_10us = (int16_t)(100000 / FRAME_HZ);
    audio_stop_playing();
    audio_clear_buffers();
    audio_start_playing((uint16_t)DMA_HALF);
    /* the ring starts at the level wanted, in silence */
    uint16_t t = ring_tail;
    for (int i = 0; i < RS_TARGET + DMA_HALF / 2; i++) ring[(t + i) & (RING - 1)] = 0;
    ring_head = (uint16_t)((t + RS_TARGET + DMA_HALF / 2) & (RING - 1));
    pcm_attach(ring, RING, &ring_head, &ring_tail);
    pcm_audio_enable(1);
    snd_edges = dma_counter;
    snd_tail = ring_tail;
    edge_seen = false;                      /* the halves begin anew */
    snd_level = RS_TARGET;
}

static void audio_release(void)
{
    pcm_audio_enable(0);
    audio_stop_playing();
}

static bool tape_hurrying;                  /* fast tape: no sound */

/* The ring at that level: samples dropped, or silence added, before the
   newest frame's worth -- a sound that has just begun, at the end of a load
   -- but not where the DMA may be taking its next half */
static void audio_level_to(int level)
{
    int n = level - snd_level, fill = ring_fill();
    int keep = (n < 0 ? fill + n : fill) - DMA_HALF;
    if (keep < 0) keep = 0;
    if (keep > FRAME_SAMPLES) keep = FRAME_SAMPLES;
    uint16_t h = ring_head, to = (uint16_t)(h + n);
    if (n < 0) {
        for (int i = keep; i > 0; i--) ring[(to - i) & (RING - 1)] = ring[(h - i) & (RING - 1)];
    } else {
        for (int i = 1; i <= keep; i++) ring[(to - i) & (RING - 1)] = ring[(h - i) & (RING - 1)];
        for (int i = keep + 1; i <= keep + n; i++) ring[(to - i) & (RING - 1)] = 0;
    }
    __asm__ volatile("" ::: "memory");
    ring_head = to & (RING - 1);
    snd_level = level;
}

/* the volume, and the step the next frames' samples are played with (at
   another Speed: speed.h's) */
static uint32_t audio_turn(const speed_state_t *speed)
{
    static int vol, muted;
    if ((c64_frames & 3) == 0 || c64_frames < 4) {
        muted = common_emu_sound_loop_is_muted();
        vol = common_emu_sound_get_volume();
    }
    /* muted: played at volume 0, never with play = 0 -- the firmware then
       writes silence without taking from the ring, and the pacing waited
       out its timeout every few frames (gmrunner's lesson) */
    pcm_audio_set(muted || tape_hurrying ? 0 : vol, 1);
    pcm_audio_enable(1);
    bool gap;
    {
        uint32_t e = dma_counter;
        uint16_t tl = ring_tail;
        int due = (int)(e - snd_edges) * DMA_HALF;
        int took = (tl - snd_tail) & (RING - 1);
        gap = due > took;
        /* (muted as well: the ring is played at volume 0, taken all the same) */
        if (gap && c64_frames > 8 && (int)(e - snd_edges) <= 14)
            c64_snd_under += (uint32_t)(due - took);
        snd_edges = e;
        snd_tail = tl;
    }
    if (speed) return speed_step(speed, RS_STEP - rs_acc / RS_KI);
    if (gap && snd_level < RS_TARGET / 2) {
        /* the DMA found the ring dry since the last frame (the loop stood
           still -- the pause menu, a disk written back): the gap is there
           already. Silence up to the level wanted, rather than the pitch
           raised its 2 % for seconds while the ring fills again (the level
           itself cannot say it: a dry ring reads 0 to -DMA_HALF) */
        audio_level_to(RS_TARGET);
        c64_snd_reprimed++;
    }
    int err = RS_TARGET - snd_level;
    rs_acc += err;
    if (rs_acc > RS_ADJ_MAX * RS_KI) rs_acc = RS_ADJ_MAX * RS_KI;
    if (rs_acc < -RS_ADJ_MAX * RS_KI) rs_acc = -RS_ADJ_MAX * RS_KI;
    int adjust = err * RS_STEP / (FRAME_SAMPLES * RS_KP) + rs_acc / RS_KI;
    if (adjust > RS_ADJ_MAX) adjust = RS_ADJ_MAX;
    if (adjust < -RS_ADJ_MAX) adjust = -RS_ADJ_MAX;
    c64_rs_adjust = adjust;
    return (uint32_t)(RS_STEP - adjust);    /* a ring running low: shorter steps, more samples */
}

/* what the SID made since the last call, into the ring */
static void audio_feed(uint32_t step)
{
    static int16_t in[2 * 256];             /* stereo: the SID in both channels */
    uint16_t h = ring_head;
    int n;
    uint32_t frame_peak = 0;
    while ((n = cbm_audio_render(in, 256)) > 0) {
        for (int k = 0; k < n; k++) {
            int x = in[2 * k], p = rs_prev;
            uint32_t ax = (uint32_t)(x < 0 ? -x : x);
            if (ax > frame_peak) frame_peak = ax;
            while (rs_pos < 65536) {
                if (((h + 1) & (RING - 1)) != ring_tail) {  /* (a full ring drops the sample) */
                    ring[h] = (int16_t)(p + (int32_t)(((int64_t)(x - p) * rs_pos) >> 16));
                    h = (uint16_t)((h + 1) & (RING - 1));
                }
                rs_pos += step;
            }
            rs_pos -= 65536;
            rs_prev = (int16_t)x;
        }
    }
    __asm__ volatile("" ::: "memory");      /* the samples before the head that shows them */
    ring_head = h;
    snd_quiet = frame_peak > QUIET_PEAK ? 0 : snd_quiet + 1;
    static uint32_t snd_peak, k;
    if (frame_peak > snd_peak) snd_peak = frame_peak;
    if (++k == 64) {
        c64_snd_peak = snd_peak;
        snd_peak = k = 0;
    }
}

static void audio_submit(void)
{
    audio_feed(audio_turn(NULL));
}

/* the frame's pacing is the panel's (frame_begin waits for the swap): this
   only stops a loop that ran ahead of the sound -- 'most' samples, two frames'
   worth over the level wanted, which the control never comes near. A DMA that stands
   still 200 ms is started again (gmrunner's lesson: the wait must not be
   endless, or the watchdog resets the console) */
static void audio_pace(int most)
{
    uint32_t t0 = HAL_GetTick();
    while (ring_level() > most) {
        uint32_t d = dma_counter;
        while (dma_counter == d) {
            wdog_refresh();
            if (HAL_GetTick() - t0 > 200) {
                ring_head = ring_tail;
                audio_restart();
                return;
            }
            cpumon_sleep();
        }
        dma_watch(d);
    }
}

/* ------------------------------------------------------------------- input */

/* D-pad and B: the joystick (port 2, or 1 from the pause menu). A: SPACE.
   The pause menu changes the two over (up to v0.1.7 A was fire). TIME: RETURN. GAME: the on-screen keyboard (osk.c), every other key; while
   it is open the buttons are its. On the Zelda console START is F1 and
   SELECT RUN/STOP. PAUSE/SET stays the firmware's menu. */
static int joy_port = 2;
static bool fire_b = true;
static bool input_anew;                     /* a state was loaded: what is held now, sent again */

enum { KEY_RETURN = 1, KEY_F1 = 4, KEY_SPACE = 60, KEY_CBM = 61, KEY_RUN_STOP = 63 };

static void input(const odroid_gamepad_state_t *joy)
{
    static bool game_was;
    bool game = joy->values[ODROID_INPUT_START] != 0;
    if (game && !game_was) osk_toggle();
    game_was = game;
    bool osk = osk_visible();
    if (osk) {
        uint32_t m = 0;
        if (joy->values[ODROID_INPUT_UP])     m |= OSK_UP;
        if (joy->values[ODROID_INPUT_DOWN])   m |= OSK_DOWN;
        if (joy->values[ODROID_INPUT_LEFT])   m |= OSK_LEFT;
        if (joy->values[ODROID_INPUT_RIGHT])  m |= OSK_RIGHT;
        if (joy->values[ODROID_INPUT_A])      m |= OSK_A;
        if (joy->values[ODROID_INPUT_B])      m |= OSK_B;
        if (joy->values[ODROID_INPUT_SELECT]) m |= OSK_TIME;
        osk_input(m, HAL_GetTick());
    }
    uint8_t bits = 0;
    if (!osk) {
        if (joy->values[ODROID_INPUT_UP])    bits |= CBM_JOY_UP;
        if (joy->values[ODROID_INPUT_DOWN])  bits |= CBM_JOY_DOWN;
        if (joy->values[ODROID_INPUT_LEFT])  bits |= CBM_JOY_LEFT;
        if (joy->values[ODROID_INPUT_RIGHT]) bits |= CBM_JOY_RIGHT;
        if (joy->values[fire_b ? ODROID_INPUT_B : ODROID_INPUT_A]) bits |= CBM_JOY_FIRE;
    }
    static uint8_t last_bits = 0xFF;
    static int last_port;
    static bool down[4];
    if (input_anew) {
        input_anew = false;
        last_bits = 0xFF;
        memset(down, 0, sizeof down);
    }
    if (bits != last_bits || joy_port != last_port) {
        if (joy_port != last_port && last_port) cbm_joystick(last_port, 0);
        cbm_joystick(joy_port, bits);
        last_bits = bits;
        last_port = joy_port;
    }
    const struct { uint8_t button, key; } keys[] = {
        { fire_b ? ODROID_INPUT_A : ODROID_INPUT_B, KEY_SPACE },
        { ODROID_INPUT_SELECT, KEY_RETURN },/* TIME */
        { ODROID_INPUT_X, KEY_F1 },         /* Zelda START */
        { ODROID_INPUT_Y, KEY_RUN_STOP },   /* Zelda SELECT */
    };
    _Static_assert(sizeof keys / sizeof keys[0] == sizeof down, "a flag a key");
    for (unsigned i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        bool d = !osk && joy->values[keys[i].button] != 0;
        if (d != down[i]) {
            cbm_key(keys[i].key, d);
            down[i] = d;
        }
    }
}

/* What the pause menu sets for a game -- its joystick port (Maniac Mansion
   and Zak McKracken want port 1) and where the 240-line frame sits in the
   picture (a game with sprites in the lower border wants it lower) -- kept
   in /data/c64/<game>.cfg ("joy=1", "view=43"), read at start and written
   when changed. */
#define VIEWS 3
static const int view_y0[VIEWS] = { 3, CBM_FRAME_Y0, 43 };   /* 40 lines of border above, 20 and 20, 40 below */
static const char *const view_name[VIEWS] = { "Top", "Middle", "Bottom" };
static int view = 1;
static char cfg_path[200];

static void cfg_load(void)
{
    FILE *f = fopen(cfg_path, "rb");
    if (!f) return;
    char line[32];
    while (fgets(line, sizeof line, f)) {
        int v;
        if (sscanf(line, "joy=%d", &v) == 1 && (v == 1 || v == 2)) joy_port = v;
        else if (sscanf(line, "view=%d", &v) == 1)
            for (int i = 0; i < VIEWS; i++)
                if (view_y0[i] == v) view = i;
    }
    fclose(f);
}

static void cfg_save(void)
{
    if (!cfg_path[0]) return;
    FILE *f = fopen(cfg_path, "wb");
    if (!f) return;
    fprintf(f, "joy=%d\nview=%d\n", joy_port, view_y0[view]);
    fclose(f);
}

static void cfg_paths(const char *rom)
{
    const char *base = strrchr(rom, '/');
    base = base ? base + 1 : rom;
    char stem[96];
    size_t n = strlen(base);
    if (n > sizeof stem - 1) {
        n = sizeof stem - 1;
        while (n > 0 && ((unsigned char)base[n] & 0xC0) == 0x80) n--;   /* not inside a UTF-8 character */
    }
    memcpy(stem, base, n);
    stem[n] = 0;
    char *dot = strrchr(stem, '.');
    if (dot) *dot = 0;
    odroid_sdcard_mkdir("/data");
    odroid_sdcard_mkdir("/data/c64");
    snprintf(cfg_path, sizeof cfg_path, "/data/c64/%s.cfg", stem);
}

/* The menu's values: written into option->value, which is where the dialog
   reads them (a buffer of its own: writing ours only changed what the next
   menu showed) */
static char joy_value[8], view_value[8];

static bool joy_port_cb(odroid_dialog_choice_t *option, odroid_dialog_event_t event, uint32_t repeat)
{
    (void)repeat;
    if (event == ODROID_DIALOG_PREV || event == ODROID_DIALOG_NEXT || event == ODROID_DIALOG_ENTER) {
        joy_port = joy_port == 2 ? 1 : 2;
        cfg_save();
    }
    snprintf(option->value, 8, "Port %d", joy_port);
    return false;
}

/* The button that is fire, B or A; the other is SPACE. Kept for all games */
#define FIRE_KEY "C64FireB"
static char fire_value[4];

static bool fire_cb(odroid_dialog_choice_t *option, odroid_dialog_event_t event, uint32_t repeat)
{
    (void)repeat;
    if (event == ODROID_DIALOG_PREV || event == ODROID_DIALOG_NEXT || event == ODROID_DIALOG_ENTER) {
        fire_b = !fire_b;
        odroid_settings_app_int32_set(FIRE_KEY, fire_b);
    }
    snprintf(option->value, 4, "%s", fire_b ? "B" : "A");
    return false;
}

static bool view_cb(odroid_dialog_choice_t *option, odroid_dialog_event_t event, uint32_t repeat)
{
    (void)repeat;
    if (event == ODROID_DIALOG_PREV || event == ODROID_DIALOG_NEXT || event == ODROID_DIALOG_ENTER) {
        view = (view + (event == ODROID_DIALOG_PREV ? VIEWS - 1 : 1)) % VIEWS;
        cbm_frame_shift(view_y0[view]);
        cfg_save();
    }
    snprintf(option->value, 8, "%s", view_name[view]);
    return false;
}

/* The datasette from the pause menu: PLAY/STOP, rewind, and fast loading
   -- while the tape moves, as many frames as the console can are run
   (speed_turn()), without sound (on at first: a turbo tape takes minutes at
   the machine's speed, The Great Escape 11; the pause menu turns it off for
   the loader's music and pictures). The choice is kept (odroid_settings). */
#define FAST_KEY "C64FastTape"
#ifndef C64_FAST_TAPE_DEFAULT
#define C64_FAST_TAPE_DEFAULT 1
#endif
static bool fast_tape;
static char tape_value[8], fast_value[4];

static void tape_value_of(char *out)
{
    cbm_tape_status_t t;
    cbm_tape_status(&t);
    if (t.size) snprintf(out, 8, "%s%u%%", t.play ? "> " : "|| ", (unsigned)((uint64_t)t.pos * 100 / t.size));
    else snprintf(out, 8, "-");
}

static bool tape_cb(odroid_dialog_choice_t *option, odroid_dialog_event_t event, uint32_t repeat)
{
    (void)repeat;
    if (event == ODROID_DIALOG_PREV || event == ODROID_DIALOG_NEXT || event == ODROID_DIALOG_ENTER) {
        cbm_tape_status_t t;
        cbm_tape_status(&t);
        cbm_tape_play(!t.play);
    }
    tape_value_of(option->value);
    return false;
}

static bool rewind_cb(odroid_dialog_choice_t *option, odroid_dialog_event_t event, uint32_t repeat)
{
    (void)option; (void)repeat;
    if (event == ODROID_DIALOG_ENTER) cbm_tape_rewind();
    return false;
}

static bool fast_cb(odroid_dialog_choice_t *option, odroid_dialog_event_t event, uint32_t repeat)
{
    (void)repeat;
    if (event == ODROID_DIALOG_PREV || event == ODROID_DIALOG_NEXT || event == ODROID_DIALOG_ENTER) {
        fast_tape = !fast_tape;
        odroid_settings_app_int32_set(FAST_KEY, fast_tape);
    }
    snprintf(option->value, 4, "%s", fast_tape ? "On" : "Off");
    return false;
}

static bool tape_moving(void)
{
    cbm_tape_status_t t;
    cbm_tape_status(&t);
    return t.moving;
}

/* Fast disk: while drive 8's motor runs, and the screen has stayed the same
   and the SID quiet for half a second -- a load at its LOADING screen, the
   minute or two a disk game takes -- as many frames as the console can are
   run (speed_turn()). A loader that plays music (a rest between its notes is
   shorter) or shows something, a demo that loads as it plays, keep the
   machine's speed, or the Speed chosen. On at first; the pause menu turns it
   off (kept). */
#define FAST_DISK_KEY   "C64FastDisk"
static bool fast_disk = true;
static char fast_disk_value[4];
static uint32_t still_frames, still_sig;

static void note_screen(void)               /* after each frame run */
{
    uint32_t sig = cbm_screen_signature();
    still_frames = sig == still_sig ? still_frames + 1 : 0;
    still_sig = sig;
}

static bool disk_loading_quietly(void)
{
    if (!fast_disk || still_frames < FRAME_HZ / 2 || snd_quiet < FRAME_HZ / 2) return false;
    cbm_disk_status_t d;
    cbm_disk_status(&d);
    return d.motor[0];
}

/* Speed, the pause menu's (or PAUSE + TIME; speed.h), and the loads that
   Fast disk and Fast tape hurry: a turn of the loop at anything but 1x. The
   first of the frames due is drawn and its swap asked for. The others are
   for nobody to see (cbm_frame_hide()) and need no buffer: they go on past
   the vblank, and nothing waits while more are due -- for two refreshes, 25
   pictures a second at least, or for two frames if those take longer. Under
   1x a turn may have none, and the picture stays for another refresh.
   A disk that loads quietly, a tape that moves, the autostart's waits: at any
   Speed, as many as fit in four refreshes, 80 ms, the watchdog's quarter. The
   disk's screen is still and its SID quiet; the tape is played at volume 0,
   its loader's music would come in pieces. */
#define SPEED_QUARTERS  8                   /* of a refresh */
#define LOAD_QUARTERS   16
_Static_assert(SPEED_FRAME == FRAME_SAMPLES, "speed.h");
static speed_state_t speed;
static bool speed_on;                       /* the last turn was not at 1x */
static void autostart(void);
static bool autostart_waiting(void);

static int32_t speed_wanted(void)
{
    if (disk_loading_quietly() || (fast_tape && tape_moving()) || autostart_waiting()) return SPEED_FULL;
    int32_t rate = speed_rate(odroid_system_get_app()->speedupEnabled);
    /* typing on the screen: over 1x a short press would last long enough
       there for the KERNAL to repeat it (DEL, the space, the cursor) */
    return rate > SPEED_ONE && osk_visible() ? SPEED_ONE : rate;
}

/* another frame fits: the turn began at DWT cycle c0, the last one took 'per' */
static bool frame_time_left(uint32_t c0, uint32_t per, uint32_t quarters)
{
    uint32_t budget = get_SystemCoreClock() / FRAME_HZ / 4 * quarters;
    return common_emu_get_dwt_cycles() - c0 + per < budget;
}

/* after frame_begin() */
static void speed_turn(int32_t rate)
{
    static uint32_t last, last_c, ended;    /* the last turn's start: refreshes, DWT cycles; and its end */
    uint32_t c0 = common_emu_get_dwt_cycles(), count = frame_counter;
    uint32_t refreshes = speed_on ? count - last : 1, second = get_SystemCoreClock();
    uint32_t elapsed = (uint32_t)((uint64_t)(c0 - last_c) * (SPEED_ONE * FRAME_HZ) / second);
    last = count;
    last_c = c0;
    /* the loop stood still between the turns (the pause menu, a state, a disk
       written back; else there is one vblank at most from one to the next):
       nothing is made up for, and it was not the game that took so long */
    bool stood = speed_on && count - ended > 1;
    if (stood) {
        refreshes = 1;
        elapsed = 0;
        c64_snd_reprimed++;
    }
    /* there the ring ran dry, and after a load it holds silence: straight to
       its level. The load's last turn is not all made up for: the ring would
       not hold as many frames' samples at once */
    bool quiet = speed_on ? stood || (speed.rate == SPEED_FULL && rate != SPEED_FULL) : snd_level < RS_TARGET / 2;
    if (!speed_on || rate != speed.rate) speed_start(&speed, rate, snd_level, speed_on || quiet);
    if (quiet) {
        if (tape_hurrying) audio_level_to(0);
        audio_level_to(speed.level = SPEED_LEVEL);
        if (refreshes > 2) refreshes = 2;
    }
    speed_on = true;
    int due = speed_due(&speed, refreshes, elapsed, snd_level), run = 0;
    tape_hurrying = rate == SPEED_FULL && tape_moving();
    uint32_t step = audio_turn(&speed), per = 0;
    while (run < due && (run < 2 || frame_time_left(c0, per, rate == SPEED_FULL ? LOAD_QUARTERS : SPEED_QUARTERS))) {
        uint32_t f0 = common_emu_get_dwt_cycles();
        autostart();
        cbm_run_frame();
        note_screen();
        if (!run) {
            frame_end();
            cbm_frame_hide(true);
        }
        audio_feed(step);
        wdog_refresh();
        per = common_emu_get_dwt_cycles() - f0;
        run++;
        /* it loaded, or sounds (what it shows is seen in the next turn's first) */
        if (rate == SPEED_FULL && speed_wanted() != SPEED_FULL) break;
    }
    cbm_frame_hide(false);
    speed_ran(&speed, run);
    if (run) {
        c64_frames++;
        c64_fast_frames += (uint32_t)run - 1;
    } else {
        lcd_wait_for_vblank();
    }
    ended = frame_counter;
}

static bool fast_disk_cb(odroid_dialog_choice_t *option, odroid_dialog_event_t event, uint32_t repeat)
{
    (void)repeat;
    if (event == ODROID_DIALOG_PREV || event == ODROID_DIALOG_NEXT || event == ODROID_DIALOG_ENTER) {
        fast_disk = !fast_disk;
        odroid_settings_app_int32_set(FAST_DISK_KEY, fast_disk);
    }
    snprintf(option->value, 4, "%s", fast_disk ? "On" : "Off");
    return false;
}

/* ------------------------------------------------------------- the game file */

enum { KIND_DISK, KIND_PROGRAM, KIND_CART, KIND_TAPE };

static bool has_ext(const char *path, const char *ext)
{
    size_t n = strlen(path), m = strlen(ext);
    if (n < m) return false;
    for (size_t i = 0; i < m; i++)
        if (tolower((unsigned char)path[n - m + i]) != ext[i]) return false;
    return true;
}

static int kind_of(const char *path)
{
    if (has_ext(path, ".d64") || has_ext(path, ".g64") || has_ext(path, ".d71")) return KIND_DISK;
    if (has_ext(path, ".crt")) return KIND_CART;
    if (has_ext(path, ".tap")) return KIND_TAPE;
    return KIND_PROGRAM;
}

/* Autostart: wait for BASIC's READY (the KERNAL waiting for a key, at
   $E5CD-$E5D4), then a disk gets LOAD"*",8,1 typed, a tape LOAD with PLAY
   pressed on the datasette, and RUN once the load is over and BASIC waits
   again with the drive or the tape still (a program that starts itself
   never comes back there); a program is put in memory and RUN. */
enum { AUTO_BOOT = 1, AUTO_LOADING, AUTO_DONE };
static int game_kind;
static const char *game_path;
static int auto_quiet;
static uint32_t auto_boot;                  /* frames run from the C64's start to its READY */
static int auto_ready;                      /* BASIC waits, or did until two frames ago */
static int auto_key;                        /* the C= key held for FOUND: frames left */

/* Nothing to see or hear but BASIC's cursor: the C64 starting (five seconds
   at most: another KERNAL may never wait where READY is looked for), and RUN
   waiting for the drive after a load. As fast as the load goes, then; with
   the keyboard on the screen someone types, at 1x. */
static bool autostart_waiting(void)
{
    if (!(game_kind == KIND_TAPE ? fast_tape : fast_disk) || osk_visible()) return false;
    if (c64_autostart == AUTO_BOOT) return auto_boot < 5 * FRAME_HZ;
    return c64_autostart == AUTO_LOADING && auto_ready && snd_quiet >= FRAME_HZ / 2;
}

/* The load icon: a floppy while drive 8's light is on or its motor runs, a
   cassette while the tape moves, in the lower right corner over the border
   (the upper right in the Top view, which leaves no border below). Drawn
   into the frame after the VIC: those lines of that buffer are written
   anew by the next frame drawn into it, so the icon goes with the load --
   not a change of the picture: fast disk still sees a still screen. On at
   first; the pause menu turns it off (kept). */
#define LOAD_ICON_KEY   "C64LoadIcon"
#define ICON_W          16
#define ICON_H          16
static bool load_icon = true;
static char load_icon_value[4];
static const char icon_disk[ICON_H][ICON_W + 1] = {   /* '#' white, '.' black, ' ' not drawn */
    "################",
    "#..............#",
    "#.##########...#",
    "#..............#",
    "#..............#",
    "#......##......#",
    "#.....#..#.....#",
    "#.....#..#.....#",
    "#......##......#",
    "#..............#",
    "#......##......#",
    "#......##......#",
    "#......##......#",
    "#......##......#",
    "#..............#",
    "################",
};
static const char icon_tape[ICON_H][ICON_W + 1] = {
    "                ",
    "                ",
    "################",
    "#..............#",
    "#.############.#",
    "#.#..........#.#",
    "#.#.##....##.#.#",
    "#.#.##....##.#.#",
    "#.#..........#.#",
    "#.############.#",
    "#..............#",
    "#...########...#",
    "#..#........#..#",
    "################",
    "                ",
    "                ",
};

static void draw_load_icon(uint16_t *fb)
{
    if (!load_icon) return;
    const char (*icon)[ICON_W + 1] = NULL;
    if (game_kind == KIND_DISK) {
        cbm_disk_status_t d;
        cbm_disk_status(&d);
        if (d.light >= 0 || d.motor[0]) icon = icon_disk;
    } else if (game_kind == KIND_TAPE && tape_moving()) {
        icon = icon_tape;
    }
    if (!icon) return;
    int x0 = LCD_W - ICON_W - 4, y0 = view == 0 ? 2 : LCD_H - ICON_H - 2;
    for (int y = 0; y < ICON_H; y++) {
        uint16_t *o = fb + (y0 + y) * LCD_W + x0;
        for (int x = 0; x < ICON_W; x++)
            if (icon[y][x] != ' ') o[x] = icon[y][x] == '#' ? 0xFFFF : 0x0000;
    }
    cbm_frame_forget_lines(slot_of(fb), y0, ICON_H);
}

static bool load_icon_cb(odroid_dialog_choice_t *option, odroid_dialog_event_t event, uint32_t repeat)
{
    (void)repeat;
    if (event == ODROID_DIALOG_PREV || event == ODROID_DIALOG_NEXT || event == ODROID_DIALOG_ENTER) {
        load_icon = !load_icon;
        odroid_settings_app_int32_set(LOAD_ICON_KEY, load_icon);
    }
    snprintf(option->value, 4, "%s", load_icon ? "On" : "Off");
    return false;
}

static bool basic_waiting(void)
{
    cbm_status_t s;
    cbm_get_status(&s);
    return s.pc >= 0xE5CD && s.pc <= 0xE5D5 && !cbm_typing();
}

static void autostart(void)                 /* before each frame run */
{
    switch (c64_autostart) {
    case AUTO_BOOT:
        auto_boot++;
        if (!basic_waiting()) return;
        if (game_kind == KIND_DISK || game_kind == KIND_TAPE) {
            cbm_type(game_kind == KIND_DISK ? "load\"*\",8,1\n" : "load\n");
            if (game_kind == KIND_TAPE) cbm_tape_play(true);
            auto_quiet = 0;
            c64_autostart = AUTO_LOADING;
        } else {
            if (!cbm_program_load(game_path, true)) fail("cannot load", game_path);
            c64_autostart = AUTO_DONE;
        }
        return;
    case AUTO_LOADING:
        /* fast tape: FOUND waits for the C= key (or 11 s) at $E4E0-$E4EA,
           which the console does not have -- pressed here */
        if (game_kind == KIND_TAPE && fast_tape) {
            cbm_status_t st;
            cbm_get_status(&st);
            if (!auto_key && st.pc >= 0xE4E0 && st.pc <= 0xE4EA) {
                cbm_key(KEY_CBM, true);
                auto_key = 3;
            } else if (auto_key && --auto_key == 0) {
                cbm_key(KEY_CBM, false);
            }
        }
        /* waiting again, the drive quiet, for a second (a frame in 66 ends in
           BASIC's interrupt) */
        if (basic_waiting()) {
            auto_ready = 3;
            cbm_disk_status_t d;
            cbm_disk_status(&d);
            cbm_tape_status_t t;
            cbm_tape_status(&t);
            auto_quiet = d.motor[0] || t.moving ? 0 : auto_quiet + 1;
        } else {
            auto_quiet = 0;
            if (auto_ready) auto_ready--;
        }
        if (auto_quiet >= FRAME_HZ) {
            cbm_type("run\n");
            c64_autostart = AUTO_DONE;
        }
        return;
    default:
        return;
    }
}

/* Disks written to by the game go back to the card once the drive has been
   quiet for 3 seconds */
static void disk_flush_when_quiet(bool now)
{
    static int quiet;
    if (!cbm_disk_dirty()) {
        quiet = 0;
        return;
    }
    cbm_disk_status_t d;
    cbm_disk_status(&d);
    quiet = d.motor[0] || d.motor[1] ? 0 : quiet + 1;
    if (now || quiet >= 3 * FRAME_HZ) {
        cbm_disk_flush();
        quiet = 0;
    }
}

/* The keyboard's disk menu: the disk images in the game's own folder, for
   games on more than one disk (only a disk game has the drive), in name
   order -- a game's sides next to each other (in the folder's own order
   the owner's card had Last Ninja's side B 15 disks after its side A) */
#define DISKS_MAX 64
static char (*disk_names)[64];
static int disk_count, disk_now = -1;
static char disk_now_name[64];              /* the disk in the drive; "": the game's own */

static int disk_name_cmp(const void *a, const void *b)
{
    const unsigned char *x = a, *y = b;
    for (;; x++, y++) {
        int cx = *x >= 'A' && *x <= 'Z' ? *x + 32 : *x, cy = *y >= 'A' && *y <= 'Z' ? *y + 32 : *y;
        if (cx != cy || !cx) return cx - cy;
    }
}

static void game_dir(char *out, size_t n)
{
    snprintf(out, n, "%s", game_path);
    char *slash = strrchr(out, '/');
    if (slash) *slash = 0;
}

int osk_disk_scan(void)
{
    disk_count = 0;
    if (game_kind != KIND_DISK) return 0;
    if (!disk_names && !(disk_names = malloc(DISKS_MAX * sizeof *disk_names))) return 0;
    char dir[192];
    game_dir(dir, sizeof dir);
    DIR d;
    FILINFO fi;
    if (f_opendir(&d, dir) != FR_OK) return 0;
    const char *cur = disk_now_name;
    if (!cur[0]) {
        cur = strrchr(game_path, '/');
        cur = cur ? cur + 1 : game_path;
    }
    while (disk_count < DISKS_MAX && f_readdir(&d, &fi) == FR_OK && fi.fname[0]) {
        if (fi.fattrib & AM_DIR) continue;
        if (kind_of(fi.fname) != KIND_DISK || strlen(fi.fname) >= sizeof *disk_names) continue;
        snprintf(disk_names[disk_count], sizeof *disk_names, "%s", fi.fname);
        disk_count++;
    }
    f_closedir(&d);
    qsort(disk_names, disk_count, sizeof *disk_names, disk_name_cmp);
    disk_now = -1;
    for (int i = 0; i < disk_count; i++)
        if (!strcmp(disk_names[i], cur)) disk_now = i;
    return disk_count;
}

const char *osk_disk_name(int i) { return i >= 0 && i < disk_count ? disk_names[i] : ""; }

int osk_disk_current(void) { return disk_now; }

int osk_disk_insert(int i)
{
    if (i < 0 || i >= disk_count) return -1;
    if (cbm_disk_dirty()) cbm_disk_flush();
    char path[256];
    game_dir(path, sizeof path);
    size_t n = strlen(path);
    snprintf(path + n, sizeof path - n, "/%s", disk_names[i]);
    if (!cbm_disk_insert(0, path)) return -1;
    disk_now = i;
    snprintf(disk_now_name, sizeof disk_now_name, "%s", disk_names[i]);
    return 0;
}

/* ------------------------------------------------------------------ the ROMs */

/* Each ROM under the names it usually goes by (VICE's among them) */
static const char *const rom_basic[] = { "basic.rom", "c64basic.rom", "basic", "basic.901226-01.bin",
                                         "basic-901226-01.bin", NULL };
static const char *const rom_kernal[] = { "kernal.rom", "c64kernal.rom", "kernal", "kernal.901227-03.bin",
                                          "kernal-901227-03.bin", NULL };
static const char *const rom_chargen[] = { "chargen.rom", "c64chargen.rom", "chargen", "characters.rom",
                                           "characters.901225-01.bin", "chargen-901225-01.bin", NULL };
static const char *const rom_1541[] = { "1541.rom", "dos1541", "dos1541.rom", "1541-ii.rom", "dos1541ii",
                                        "1541-II.251968-03.bin", "dos1541ii-251968-03.bin",
                                        "dos1541-325302-01+901229-05.bin", NULL };

static uint8_t *load_rom(const char *const *names, size_t size)
{
    char path[96];
    for (int i = 0; names[i]; i++) {
        snprintf(path, sizeof path, ROM_DIR "/%s", names[i]);
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        uint8_t *p = malloc(size);
        size_t n = p ? fread(p, 1, size, f) : 0;
        fclose(f);
        if (n == size) return p;
        free(p);
    }
    return NULL;
}

/* ------------------------------------------------------ firmware callbacks */

/* Save states (../src/state.c): the machine's values, none of this port's
   memory. What the player has set since (the joystick's port, the view, the
   fast loads) stays as it is, and the keys held when it was saved are let
   go. The sound is stopped meanwhile, as the ring gets nothing, and started
   again. A state that is not loaded says so on the screen: at power-on the
   game starts afresh instead */
static void state_front(cbm_state_t *s)     /* (CBM_STATE_FRONT: its version) */
{
    uint32_t step = c64_autostart;
    STATE(s, step);
    c64_autostart = step;
    STATE(s, auto_quiet);
    STATE(s, auto_key);
    STATE(s, disk_now_name);
}

static cbm_state_opts_t state_opts(void)
{
    return (cbm_state_opts_t){ .game = ACTIVE_FILE ? ACTIVE_FILE->path : "",
                               .game_size = ACTIVE_FILE ? ACTIVE_FILE->size : 0,
                               .front = state_front, .busy = wdog_refresh };
}

static bool save_state(const char *path)
{
    if (c64_stage != ST_RUNNING) return false;
    cbm_state_opts_t o = state_opts();
    audio_release();
    uint32_t t0 = HAL_GetTick();
    bool ok = cbm_state_save(path, &o);
    c64_state_ms_save = HAL_GetTick() - t0;
    printf("c64: state %s %s\n", ok ? "saved to" : "NOT saved to", path);
    audio_restart();
    return ok;
}

static bool load_state(const char *path)
{
    if (c64_stage != ST_RUNNING && c64_stage != ST_LOADED) return false;
    static const char *const why[] = { "", "no file", "damaged file", "another version", "another game", "half read" };
    cbm_state_opts_t o = state_opts();
    picture_let_go();                       /* (a disk's tracks may need the memory) */
    audio_release();
    uint32_t t0 = HAL_GetTick();
    int r = cbm_state_load(path, &o);
    c64_state_ms_load = HAL_GetTick() - t0;
    if (r == CBM_STATE_FAILED) fail("save state", why[r]);  /* (the machine is not whole) */
    if (r == CBM_STATE_OK) {
        cbm_keys_release();
        osk_reset();
        input_anew = true;
        still_frames = 0;
        for (int i = 0; i < CBM_FRAME_SLOTS; i++) forget[i] = true;
        c64_states_loaded++;
    } else {
        printf("c64: state %s not loaded: %s\n", path, why[r]);
        if (r != CBM_STATE_NONE) {          /* (none: a game started at power-on, nothing saved) */
            char s[41];
            snprintf(s, sizeof s, "Save not loaded: %s", why[r]);
            osk_toast_for(s, 4 * FRAME_HZ);
        }
    }
    audio_restart();
    return r == CBM_STATE_OK;
}

static void core_shutdown(void)
{
    picture_let_go();
    if (c64_stage == ST_RUNNING) disk_flush_when_quiet(true);
}

static void sleep_wake(void)
{
    odroid_audio_init(SAMPLE_RATE);
    audio_restart();
}

/* ------------------------------------------------------------------ errors */

static void fail(const char *what, const char *detail)
{
    c64_stage = ST_FAILED;
    audio_release();
    printf("c64: %s %s\n", what, detail ? detail : "");
    gw_firmware_abi()->draw_error_screen("C64", what, detail ? detail : "");
    lcd_swap();
    for (;;) {
        wdog_refresh();
        odroid_gamepad_state_t joy;
        odroid_input_read_gamepad(&joy);
        if (joy.values[ODROID_INPUT_B] || joy.values[ODROID_INPUT_POWER])
            odroid_system_switch_app(0);
        HAL_Delay(20);
    }
}

/* -------------------------------------------------------------------- main */

/* A block for the heap with its start rounded up and its end down to 8
   bytes (all TLSF needs: at 4 KB, as it was, each block lost up to 8 KB),
   and no more than cap */
static void *heap_block(void *p, size_t n, size_t cap, size_t *out)
{
    *out = 0;
    if (!p) return NULL;
    uintptr_t a = ((uintptr_t)p + 7) & ~(uintptr_t)7, e = ((uintptr_t)p + n) & ~(uintptr_t)7;
    if (e <= a) return NULL;
    *out = e - a < cap ? e - a : cap;
    return (void *)a;
}

extern char __CORE_ITCM_CODE_END__[] __attribute__((weak));

static void heap_setup(void)
{
    ram_start = (uint32_t)&__CORE_BSS_END__;
    size_t avail = ram_get_free_size();
    size_t heap_n = avail > RAM_RESERVE ? avail - RAM_RESERVE : 0;
    void *heap_mem = heap_n ? heap_block(ram_malloc(heap_n), heap_n, SIZE_MAX, &heap_n) : NULL;
    if (!heap_mem || !c64_heap_init(heap_mem, heap_n)) fail("no memory for the heap", NULL);
    size_t dn = dtc_get_free_size(), an = ahb_get_free_size(), dtc_n = 0, ahb_n = 0;
    if (dn > 16 * 1024) {
        dtc_n = dn - 2 * 1024;
        void *p = heap_block(dtc_malloc(dtc_n), dtc_n, DTCM_HEAP_MAX, &dtc_n);
        if (!c64_heap_add(p, dtc_n)) dtc_n = 0;
    }
    if (an > AHB_LEAVE + 16 * 1024) {
        ahb_n = an - AHB_LEAVE;
        void *p = heap_block(ahb_malloc(ahb_n), ahb_n, AHB_HEAP_MAX, &ahb_n);
        if (!c64_heap_add(p, ahb_n)) ahb_n = 0;
    }
    /* what the ITCM has after the core's code (the chips, c64_itcm1.ld:
       ~30 KB of 64): data there is read and written at full speed. The
       SD card is read through the firmware's own buffer and copied, so a
       disk's track can be here too. The firmware's logo cache asks the
       ITCM for 8 KB blocks and copes without; itc_malloc refuses with
       0xffffffff, not NULL. A block inside the core's code is refused */
    size_t in = itc_get_free_size(), itc_n = 0;
    if (in > 4096 + 256) {
        itc_n = in - 256;
        void *p = itc_malloc(itc_n);
        if (p == (void *)0xffffffff || (__CORE_ITCM_CODE_END__ && (char *)p < __CORE_ITCM_CODE_END__)) p = NULL;
        p = heap_block(p, itc_n, SIZE_MAX, &itc_n);
        if (!c64_heap_add(p, itc_n)) itc_n = 0;
    }
    c64_heap_size = (uint32_t)(heap_n + dtc_n + ahb_n + itc_n);
    printf("c64: heap %u KB + DTCM %u KB (of %u free) + AHB %u KB (of %u free) + ITCM %u KB\n", (unsigned)(heap_n >> 10),
           (unsigned)(dtc_n >> 10), (unsigned)(dn >> 10), (unsigned)(ahb_n >> 10), (unsigned)(an >> 10),
           (unsigned)(itc_n >> 10));
}

/* The game's file where the firmware maps it from its flash (put there
   once): a tape or a cartridge is read there, not copied. A precaution: the
   data cache first lets go what it may hold of those addresses, so that what
   is read is what the flash holds now. On the Cortex-M7 an address written
   to DCCIMVAC does that for its line, 32 bytes */
static const uint8_t *flash_file(uint32_t *size)
{
    volatile uint32_t *const dccimvac = (volatile uint32_t *)0xE000EF70;
    *size = ACTIVE_FILE->size;
    const uint8_t *file = odroid_overlay_cache_file_in_flash(game_path, size, false);
    if (!file) return NULL;
    uintptr_t end = (uintptr_t)file + *size;
    for (uintptr_t line = (uintptr_t)file & ~(uintptr_t)31; line < end; line += 32) *dccimvac = line;
    __asm__ volatile("dsb" ::: "memory");
    return file;
}

void app_main(uint8_t load, uint8_t start_paused, int8_t save_slot)
{
    (void)start_paused;                      /* a loaded state goes on at once */
    gw_core_bridge_init();
    c64_stage = ST_ENTRY;

    common_emu_state.pause_after_frames = 0;
    odroid_system_init(APP_ID, SAMPLE_RATE);
    odroid_system_emu_init(&load_state, &save_state, &screenshot, &core_shutdown, &sleep_wake, NULL, NULL);
    lcd_clear_buffers();
    /* a PAL C64's 50.125 frames a second on a panel refreshed as often: a
       frame has the whole 20 ms before its swap waits a refresh (at 60 Hz
       one over 16.7 ms waited two, 30 frames a second, the sound in pieces),
       and no 50-on-60 judder. The firmware takes millihertz since 42899458
       (PLL3's fractional divider; the ABI this core needs is later); its
       plain 50 is 49.70 */
    lcd_set_refresh_rate(50);
    lcd_set_refresh_rate(50125);
    heap_setup();
    c64_stage = ST_HEAP;

    if (!ACTIVE_FILE || !ACTIVE_FILE->path[0]) fail("no game selected", NULL);
    game_path = ACTIVE_FILE->path;
    game_kind = kind_of(game_path);

    cbm_config_t cfg = {
        .model = CBM_MODEL_C64,
        .ram = malloc(64 * 1024),
        .basic = load_rom(rom_basic, 8192),
        .kernal = load_rom(rom_kernal, 8192),
        .chargen = load_rom(rom_chargen, 4096),
        .drive_rom = game_kind == KIND_DISK ? load_rom(rom_1541, 16384) : NULL,
        .frame = lcd_get_active_buffer(),
    };
    if (!cfg.ram) fail("out of memory", "for the C64's RAM");
    if (!cfg.basic || !cfg.kernal || !cfg.chargen)
        fail("C64 ROMs missing", ROM_DIR ": basic.rom, kernal.rom, chargen.rom");
    if (game_kind == KIND_DISK && !cfg.drive_rom) fail("1541 ROM missing", ROM_DIR ": 1541.rom");
    c64_stage = ST_ROMS;
    osk_init(cfg.chargen);
    cfg_paths(game_path);
    cfg_load();
    fire_b = odroid_settings_app_int32_get(FIRE_KEY, 1) != 0;

    slot_of(cfg.frame);
    /* before cbm_init: sid_init() makes the SID's event queue only if the
       sound is on by then, and without it every write to the SID is dropped
       -- the console played silence, the ring full, no gap to count */
    cbm_audio_enable(true);
    if (!cbm_init(&cfg)) fail("out of memory", "for the emulation");
    c64_stage = ST_INIT;

    if (game_kind == KIND_DISK && !cbm_disk_insert(0, game_path)) fail("cannot read the disk", game_path);
    if (game_kind == KIND_DISK) fast_disk = odroid_settings_app_int32_get(FAST_DISK_KEY, 1) != 0;
    if (game_kind == KIND_DISK || game_kind == KIND_TAPE)
        load_icon = odroid_settings_app_int32_get(LOAD_ICON_KEY, 1) != 0;
    if (game_kind == KIND_TAPE) {
        uint32_t size;
        const uint8_t *tap = flash_file(&size);
        if (!tap || !cbm_tape_insert_image(tap, size, game_path)) fail("cannot use the tape", game_path);
        fast_tape = odroid_settings_app_int32_get(FAST_KEY, C64_FAST_TAPE_DEFAULT) != 0;
    }
    if (game_kind == KIND_CART) {
        uint32_t size;
        const uint8_t *crt = flash_file(&size);
        if (!crt || !cbm_cart_insert_image(crt, size, game_path)) fail("cannot use the cartridge", game_path);
    }
    c64_autostart = game_kind == KIND_CART ? AUTO_DONE : AUTO_BOOT;
    c64_stage = ST_LOADED;
    {
        size_t s, u, p;
        c64_heap_stats(&s, &u, &p);
        printf("c64: %s, %u KB of %u KB in use\n", ACTIVE_FILE->name, (unsigned)(u >> 10), (unsigned)(s >> 10));
    }
    /* "Resume": the state the firmware keeps for the slot, into the game
       just made */
    if (load) odroid_system_emu_load_state(save_slot);

    audio_restart();
    cbm_frame_shift(view_y0[view]);         /* (after cbm_init: it forgets the frames' lines) */
    c64_stage = ST_RUNNING;
    common_emu_enable_dwt_cycles();
    for (;;) {
        wdog_refresh();
        {
            /* a probe's save and load, between two frames as the menu's */
            static uint32_t load_at;
            uint32_t cmd = c64_state_probe;
            if (cmd) {
                c64_state_probe = 0;
                if (cmd == 1 || cmd == 3) save_state(PROBE_STATE);
                if (cmd == 2) load_state(PROBE_STATE);
                if (cmd == 3) load_at = c64_frames + 250;
            } else if (load_at && c64_frames >= load_at) {
                load_at = 0;
                load_state(PROBE_STATE);
            }
        }
        common_emu_frame_loop();
        odroid_gamepad_state_t joy;
        odroid_input_read_gamepad(&joy);
        tape_value_of(tape_value);
        snprintf(fast_value, sizeof fast_value, "%s", fast_tape ? "On" : "Off");
        snprintf(fast_disk_value, sizeof fast_disk_value, "%s", fast_disk ? "On" : "Off");
        snprintf(load_icon_value, sizeof load_icon_value, "%s", load_icon ? "On" : "Off");
        snprintf(joy_value, sizeof joy_value, "Port %d", joy_port);
        snprintf(fire_value, sizeof fire_value, "%s", fire_b ? "B" : "A");
        snprintf(view_value, sizeof view_value, "%s", view_name[view]);
        /* only the rows the game has: the dialog shows a row it cannot
           select (enabled 0) all the same, as if it could */
        odroid_dialog_choice_t options[8];  /* a tape's seven and the last */
        int no = 0;
        options[no++] = (odroid_dialog_choice_t){ 100, "Joystick", joy_value, 1, &joy_port_cb };
        options[no++] = (odroid_dialog_choice_t){ 107, "Fire button", fire_value, 1, &fire_cb };
        options[no++] = (odroid_dialog_choice_t){ 104, "Screen", view_value, 1, &view_cb };
        if (game_kind == KIND_TAPE) {
            options[no++] = (odroid_dialog_choice_t){ 101, "Tape", tape_value, 1, &tape_cb };
            options[no++] = (odroid_dialog_choice_t){ 102, "Rewind tape", (char *)"", 1, &rewind_cb };
            options[no++] = (odroid_dialog_choice_t){ 103, "Fast tape", fast_value, 1, &fast_cb };
        }
        if (game_kind == KIND_DISK)
            options[no++] = (odroid_dialog_choice_t){ 105, "Fast disk", fast_disk_value, 1, &fast_disk_cb };
        if (game_kind == KIND_DISK || game_kind == KIND_TAPE)
            options[no++] = (odroid_dialog_choice_t){ 106, "Load icon", load_icon_value, 1, &load_icon_cb };
        options[no++] = (odroid_dialog_choice_t)ODROID_DIALOG_CHOICE_LAST;
        common_emu_input_loop(&joy, options, &repaint);
        picture_let_go();                   /* (the menu, if it was open, is closed) */
        input(&joy);

        int32_t rate = speed_wanted();
        bool vblank = frame_begin();
        if (rate != SPEED_ONE) {
            speed_turn(rate);
            disk_flush_when_quiet(false);
            audio_pace(SPEED_LEVEL + 3 * FRAME_SAMPLES);
            continue;
        }
        if (speed_on) {
            if (!vblank && speed.run) {     /* that turn went on past it */
                lcd_wait_for_vblank();
                sound_at_vblank();
            }
            if (tape_hurrying) audio_level_to(0);           /* the loader's, not heard until now */
            if (tape_hurrying || snd_level > RS_TARGET) audio_level_to(RS_TARGET);
            speed_on = tape_hurrying = false;
        }
        autostart();
        uint32_t c0 = common_emu_get_dwt_cycles();
        cbm_run_frame();
        uint32_t c1 = common_emu_get_dwt_cycles();
        note_screen();
        frame_end();
        audio_submit();
        disk_flush_when_quiet(false);
        c64_frames++;
        {
            static uint32_t sum, top, k;
            uint32_t c = c1 - c0;
            sum += c;
            if (c > top) top = c;
            if (++k == 64) {
                c64_cyc_mean = sum / 64;
                c64_cyc_max = top;
                sum = top = k = 0;
                size_t hs, hu, hp;
                c64_heap_stats(&hs, &hu, &hp);
                c64_heap_used = (uint32_t)hu;
                c64_heap_peak = (uint32_t)hp;
            }
        }
        audio_pace(RS_TARGET + 2 * FRAME_SAMPLES);
    }
}
