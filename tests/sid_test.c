/* The SID's filter at every resonance and all along the cutoff, under a loud
   voice: it has to stay within bounds. Up to v0.1.7 it ran away to infinity
   at resonance 0 or 1 with the cutoff high, and the sound was gone.
   (built and run by make test) */
#include <stdio.h>
#include "../third_party/cbm/sid.c"

cbm_t cbm;

int main(void)
{
    int bad = 0, n = 0;
    float peak = 0;
    for (int res = 0; res < 16; res++) {
        for (int fc = 0; fc < 2048; fc += 23) {         /* 0 and 2047 among them */
            static const uint8_t voice[7] = { 0x00, 0x21, 0x00, 0x08, 0x41, 0x00, 0xF0 };
            memset(&ren, 0, sizeof ren);
            for (int i = 0; i < 3; i++) voice_reset(&ren.v[i]);
            synth_write(0x15, fc & 7);
            synth_write(0x16, fc >> 3);
            synth_write(0x17, res << 4 | 1);
            synth_write(0x18, 0x1F);
            for (int i = 0; i < 7; i++) synth_write(i, voice[i]);
            for (int i = 0; i < 2000; i++) sample();
            float top = fmaxf(fabsf(ren.lp), fabsf(ren.bp));
            n++;
            if (!(top < 32768.0f)) {
                bad++;
                printf("BAD resonance %d cutoff %d: %g\n", res, fc, top);
            } else if (top > peak) {
                peak = top;
            }
        }
    }
    printf("SID filter: %d settings, %d out of bounds, the highest %.0f\n", n, bad, peak);
    return bad != 0;
}
