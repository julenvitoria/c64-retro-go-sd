/* port/speed.h with a model of the console around it: the speed reached,
   and a sound ring that must not run dry. A turn is c64_main.c's
   speed_turn(): it waits for the swap, runs a frame that is shown (a part
   'shown' of a refresh), asks for its swap and runs the others due (a part
   'hidden' each), two at least and two refreshes at most. The frames'
   weight moves by 'jitter' from one to the next, and by 'scene' every two
   seconds, all at once. 'loads': half a second in every three a disk loads,
   which weighs more than a light game; after 25 frames (a still, silent
   screen: disk_loading_quietly()) as fast as it can, four refreshes a turn.
   cc -O2 -Iport tests/speed_test.c -lm -o speed_test && ./speed_test */
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "speed.h"

#define FRAME ((double)SPEED_FRAME)
#define SPAN 2.0                            /* SPEED_QUARTERS */

static int bad;
static double t, ring, dry, late;           /* the samples missing: all, and after two seconds */

static void spend(double r)
{
    t += r;
    ring -= r * FRAME;
    if (ring < 0) {
        dry -= ring;
        if (t > 100) late -= ring;
        ring = 0;
    }
}

static double wild(void) { return 2.0 * rand() / RAND_MAX - 1; }

static void try(int speedup, double shown, double hidden, double jitter, double scene, bool loads)
{
    speed_state_t s;
    int32_t rate = speed_rate(speedup);
    double x = rate / 65536.0, swap = 0, t0 = 0, plo = 9, phi = 0, low = 1e9, high = 0, weight = 1, next = 100, begun = 0;
    long frames = 0, pictures = 0, f0 = 0, p0 = 0, loading = 0;
    int same = 0, most_same = 0, was = -1;  /* pictures one after another of even frames, or of odd ones */
    uint32_t last = 0;
    t = 0.3;
    ring = FRAME * 1.25;                    /* RS_TARGET */
    dry = late = 0;
    srand(1);
    speed_start(&s, rate, (int)ring, false);
    while (t < 6000) {
        if (t >= 600 && !t0) { t0 = t; f0 = frames; p0 = pictures; }
        if (t >= next) { weight = 1 + scene * wild(); next += 100; }
        bool motor = loads && fmod(t, 150) > 125;
        if (!motor) loading = 0;
        bool load = motor && loading >= 25;
        if (swap > t) spend(swap - t);
        uint32_t count = (uint32_t)(t + 0.02), refreshes = last ? count - last : 1;     /* the panel's line 239, before the vblank */
        if (s.rate != (load ? SPEED_FULL : rate)) {
            if (!load) {
                ring = s.level = SPEED_LEVEL;               /* audio_level_to() */
                if (refreshes > 2) refreshes = 2;
            }
            speed_start(&s, load ? SPEED_FULL : rate, (int)ring, true);
        }
        int due = speed_due(&s, refreshes, (uint32_t)((t - begun) * 65536), (int)ring), run = 0;
        double step = speed_step(&s, 65536) / 65536.0, per = 0;
        last = count;
        begun = t;
        while (run < due && (run < 2 || t - begun + per < (load ? 4 : SPAN))) {
            per = (motor ? run ? .57 : .65 : run ? hidden : shown) * weight * (1 + jitter * wild());
            spend(per);
            if (t > 100 && ring < low) low = ring;
            if (!run) {
                swap = ceil(t + 1e-6);
                same = (int)(frames & 1) == was ? same + 1 : 1;
                was = (int)(frames & 1);
                if (t > 100 && same > most_same) most_same = same;
            }
            ring += FRAME / step;
            if (t > 100 && ring > high) high = ring;
            run++;
        }
        loading += motor ? run : 0;
        speed_ran(&s, run);
        frames += run;
        pictures += run > 0;
        if (!run) spend(floor(t + 0.02) + 0.98 - t);
        spend(0.01);
        if (ring > SPEED_LEVEL + 3 * FRAME) spend((ring - SPEED_LEVEL) / FRAME - 3);        /* audio_pace() */
        if (t > 200 && !loads) {
            if (step < plo) plo = step;
            if (step > phi) phi = step;
        }
    }
    int n = 1 + (int)((SPAN - shown) / hidden);             /* the most frames in a turn */
    double most = n / (shown + (n - 1) * hidden + 0.01), can = x < most ? x : most;
    double got = (frames - f0) / (t - t0), wobble = (phi - plo) / can;
    bool light = x < most * 0.97;
    bool ok = (loads || got < x + 0.01) && high < 4000 && dry - late < 500 && late < (scene ? 600 : 1)
        && (scene || loads || (got > can * (light ? 0.995 : 0.94) && wobble < (light ? 0.06 : 0.15)))
        && (x != 2 || !light || scene || loads || most_same < 25);      /* what blinks is seen to */
    printf("%s %.2fx, frames of %2.0f and %2.0f %% +-%2.0f, scenes +-%2.0f %%%s: %.3fx of %.2f, %4.1f pictures/s, "
           "ring %4.0f-%4.0f, pitch %.2f-%.2f, gaps %.0f ms at the start, %.0f after, %d even or odd frames shown on end\n",
           ok ? "OK " : "BAD", x, shown * 100, hidden * 100, jitter * 100, scene * 100, loads ? ", loads" : "", got, can,
           (pictures - p0) / (t - t0) * 50.125, low, high, plo, phi, (dry - late) / 31.2, late / 31.2, most_same);
    bad += !ok;
}

int main(void)
{
    /* titles, games, two frames in just over a refresh, disks loading, the heaviest demo */
    static const double game[][2] = { { .30, .24 }, { .44, .34 }, { .55, .47 }, { .65, .57 }, { .85, .75 } };
    for (unsigned g = 0; g < sizeof game / sizeof game[0]; g++)
        for (int s = -2; s <= 4; s++) if (s) {
            try(s, game[g][0], game[g][1], 0.1, 0, false);
            try(s, game[g][0], game[g][1], 0.1, 0.25, false);
            try(s, game[g][0], game[g][1], 0.1, 0, true);
        }
    if (bad) printf("%d BAD\n", bad);
    else printf("all OK\n");
    return bad != 0;
}
