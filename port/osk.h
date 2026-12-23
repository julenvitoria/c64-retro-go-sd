/* The on-screen keyboard (osk.c): the C64's keys, a disk menu, short notices.

   A port of DosAT's on-screen keyboard (x86_osk.c, the same as DosXT's and
   ScummVM's cores have), so a player moving between the cores finds it
   where it was: GAME opens and closes it, the d-pad moves (held, it
   repeats), A presses the key under the cursor -- down while A is -- B is
   DEL and TIME a sticky SHIFT; blue caps, a yellow cursor, a latched
   modifier green for the next key and red locked. The key rows sit in the
   border bands above and below the C64's 320 x 200, so the game stays in
   view. What changed is underneath: each cap is a C64 key (its matrix
   number, cbm_key()), and the labels are drawn with the C64's own
   character ROM.

   Buttons are a bitmask (OSK_*), built by c64_main.c from the gamepad. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define OSK_UP      (1u << 0)
#define OSK_DOWN    (1u << 1)
#define OSK_LEFT    (1u << 2)
#define OSK_RIGHT   (1u << 3)
#define OSK_A       (1u << 4)
#define OSK_B       (1u << 5)
#define OSK_GAME    (1u << 6)
#define OSK_TIME    (1u << 7)

/* the character ROM (4 KB: its second half, upper and lower case, is used) */
void osk_init(const uint8_t *chargen);

/* the keyboard or the disk menu has the buttons */
bool osk_visible(void);

/* GAME: open or close (keys still down are let go) */
void osk_toggle(void);

/* the keys it held are up already (a save state was loaded) */
void osk_reset(void);

/* one frame of buttons, while visible; now in milliseconds */
void osk_input(uint32_t buttons, uint32_t now_ms);

/* over the frame the VIC drew into fb (320 x 240 RGB565); true if it drew,
   i.e. this buffer's border bands (or all of it) are not the VIC's */
bool osk_draw(uint16_t *fb);

/* a notice over the top band for a second and a half, keyboard open or not */
void osk_toast(const char *s);
/* the same for so many frames; at most 40 characters */
void osk_toast_for(const char *s, int frames);

/* The disk menu (the "D8" cap), the list the main file's to give:
     scan     list the disk images, return how many
     name     the i-th, at most 38 characters
     current  the index of the one in drive 8, or -1
     insert   put the i-th in drive 8; 0 on success */
int osk_disk_scan(void);
const char *osk_disk_name(int i);
int osk_disk_current(void);
int osk_disk_insert(int i);
