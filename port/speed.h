/* The pause menu's Speed (0.5x to 3x): how many C64 frames each turn of the
   main loop runs, and how fast their sound is played. Every refresh of the
   panel is worth 'rate' frames; what is left is owed to the next turn, up
   to SPEED_DEBT frames, and what did not fit beyond that is dropped: the
   console goes as fast as it can.
   The sound is played faster or slower, the pitch with it, as a tape is, at
   the speed reached ('got'): the rate, while all the frames due are run;
   when they are not, or they took longer than that, the last turn's frames
   by the time they took. The ring of samples in between must not run dry:
   its level at the start of the turns, smoothed (it goes up and down with
   the frames each had: at 0.5x one or none), nudges the pitch, and 'got'
   follows at once when the turn was a sixth slower (a scene that weighs
   more, a disk that begins to load), quickly in the first turns and while
   the level is far from the one wanted, slowly when not (a steady pitch).
   Only arithmetic, so that the PC tests it (tests/speed_test.c). */
#ifndef C64_SPEED_H
#define C64_SPEED_H
#include <stdint.h>
#include <stdbool.h>

#define SPEED_ONE       65536               /* 1x, 16.16 */
#define SPEED_FULL      (SPEED_ONE * 8)     /* a load: more than the console can */
#define SPEED_DEBT      2
#define SPEED_FRAME     624                 /* the samples the DMA plays in a refresh */
#define SPEED_LEVEL     (SPEED_FRAME * 11 / 4)  /* the ring's level wanted, a frame and a half's worth over 1x's */
#define SPEED_FAR       (SPEED_FRAME / 2)   /* off it: 'got' follows in 3 refreshes, else in 16 */

typedef struct {
    int32_t rate;                           /* C64 frames a refresh wanted, 16.16 */
    int32_t got;                            /* and reached, smoothed */
    int32_t owed;                           /* from the turns before */
    int level;                              /* the ring's, smoothed */
    int run;                                /* the last turn's frames */
    bool behind;                            /* and more were due */
    int first;                              /* turns yet of the first ones */
} speed_state_t;

/* the firmware's SPEEDUP_0_5x (-2) ... SPEEDUP_3x (4) */
static inline int32_t speed_rate(int speedup)
{
    static const int32_t rate[] = { SPEED_ONE / 2, SPEED_ONE * 3 / 4, SPEED_ONE, SPEED_ONE * 5 / 4,
                                    SPEED_ONE * 3 / 2, SPEED_ONE * 2, SPEED_ONE * 3 };
    return speedup < -2 || speedup > 4 ? SPEED_ONE : rate[speedup + 2];
}

/* Another rate. From 1x the pitch starts under it: the ring fills up to its
   level meanwhile, or does not run dry in a game too heavy for the speed.
   'going', the ring at its level (from another one, or the pause menu): what
   was reached goes for the new one too, but for a load, which weighs more
   than a game (and is quiet) */
static inline void speed_start(speed_state_t *s, int32_t rate, int level, bool going)
{
    int32_t first = rate < SPEED_ONE * 2 ? rate / 3 * 2 : SPEED_ONE / 3 * 4;
    if (!going) {
        s->got = first;
        s->level = level;
    } else if (s->got > rate) {
        s->got = rate;
    } else if (s->got < first || rate == SPEED_FULL) {
        s->got = first;
    }
    s->rate = rate;
    s->owed = rate < SPEED_ONE ? SPEED_ONE - rate : 0;      /* the first turn runs a frame */
    s->run = 0;
    s->behind = false;
    s->first = 6;
}

/* The frames due in a turn, 'refreshes' and 'elapsed' (16.16 refreshes, the
   exact time) after the last one began; 'elapsed' 0: it does not count, the
   loop stood still in between (the pause menu) */
static inline int speed_due(speed_state_t *s, uint32_t refreshes, uint32_t elapsed, int level)
{
    int32_t now = s->run ? s->rate : s->got;
    if (elapsed && (s->behind || (s->run > 1 && elapsed > SPEED_ONE * 5 / 4))) {
        int64_t reached = ((int64_t)s->run << 32) / elapsed;
        if (reached < now) now = (int32_t)reached;
    }
    int n = (int)refreshes;
    s->level += (level - s->level) * n / 8;
    int off = s->level - SPEED_LEVEL;
    int follow = now < s->got / 6 * 5 ? 1 : s->first || off > SPEED_FAR || off < -SPEED_FAR ? 3 : 16;
    if (s->first) s->first--;
    s->got += (now - s->got) / follow * (n < follow ? n : follow);
    s->owed += s->rate * n;
    int due = s->owed / SPEED_ONE;
    /* 2x: three frames and one, not two and two -- of every two the same one
       would be shown, and what a game draws every other frame (one that is
       hit, blinking) would stay, or be gone */
    return s->rate == SPEED_ONE * 2 && due == 2 ? 3 : due;
}

/* The step of the turn's sound, 'step' at 1x: 5 % shorter (more samples)
   for each frame's worth the ring's level is short of, a sixth at most */
static inline uint32_t speed_step(const speed_state_t *s, int32_t step)
{
    int32_t adjust = (SPEED_LEVEL - s->level) * step / (SPEED_FRAME * 20);
    if (adjust > step / 6) adjust = step / 6;
    if (adjust < -step / 6) adjust = -step / 6;
    return (uint32_t)((int64_t)(step - adjust) * s->got / SPEED_ONE);
}

/* 'run' of the frames due were run */
static inline void speed_ran(speed_state_t *s, int run)
{
    s->owed -= run * SPEED_ONE;
    s->run = run;
    s->behind = s->owed >= SPEED_ONE;
    if (s->owed > SPEED_ONE * SPEED_DEBT) s->owed = SPEED_ONE * SPEED_DEBT + s->owed % SPEED_ONE;
}

#endif
