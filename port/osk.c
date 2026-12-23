/* The on-screen keyboard: see osk.h. Ported from DosAT's x86_osk.c (its
   layout rules, navigation, sticky modifiers, held keys, disk menu and
   notices); the keys are the C64's and the drawing is into the RGB565 LCD
   buffer. No mouse mode: the C64 has none to drive. */
#include <string.h>

#include "cbm.h"
#include "osk.h"

/* ------------------------------------------------------------------ layout

   Four rows, two in each 20-row border band: rows 2..9 and 11..18 above
   the picture (frame rows 20..219), 221..228 and 230..237 below. A cap is
   its label's characters x 8 + 4 px wide, its last column the gap; a row
   must total <= 320 px (osk_init() checks and osk_row_overflow says). */

enum {
    A_KEY = 0,      /* the key (with the latched modifiers) */
    A_KEY_SHIFT,    /* the key with SHIFT, this once (cursor up, left) */
    A_SHIFT,        /* SHIFT: next key, locked, off */
    A_LOCK,         /* SHIFT LOCK: locked or off */
    A_CBM,          /* C=, for the next key */
    A_CTRL,         /* CTRL, for the next key */
    A_DISK,         /* the disk menu */
    A_CLOSE,        /* close the keyboard */
};

typedef struct {
    char label[4];
    uint8_t key;    /* C64 key: matrix row x 8 + column, 88 RESTORE */
    uint8_t act;
} osk_key_t;

/* labels: ASCII as the C64's upper/lower case set draws it; '\\' is the
   pound, '^' the up arrow, '_' the left arrow (C64 keys); 0x18-0x1B the
   cursor arrows (drawn here) */
#define K(lbl, key)     { lbl, (key), A_KEY }
#define KS(lbl, key)    { lbl, (key), A_KEY_SHIFT }
#define KA(lbl, act)    { lbl, 0, (act) }

enum {
    K_DEL = 0, K_RETURN = 1, K_RIGHT = 2, K_F7 = 3, K_F1 = 4, K_F3 = 5, K_F5 = 6, K_DOWN = 7,
    K_LSHIFT = 15, K_HOME = 51, K_CTRL = 58, K_SPACE = 60, K_CBM = 61, K_STOP = 63, K_RESTORE = 88,
};

static const osk_key_t r0[] = {                 /* 12+120+48+28+28+80 = 304 px */
    K("_", 57), K("1", 56), K("2", 59), K("3", 8), K("4", 11), K("5", 16), K("6", 19), K("7", 24),
    K("8", 27), K("9", 32), K("0", 35), K("+", 40), K("-", 43), K("\\", 48), K("Hom", K_HOME),
    K("Del", K_DEL), K("F1", K_F1), K("F3", K_F3), K("F5", K_F5), K("F7", K_F7),
};
static const osk_key_t r1[] = {                 /* 28+120+36+28+20 = 232 px */
    KA("Ctl", A_CTRL), K("Q", 62), K("W", 9), K("E", 14), K("R", 17), K("T", 22), K("Y", 25),
    K("U", 30), K("I", 33), K("O", 38), K("P", 41), K("@", 46), K("*", 49), K("^", 54),
    K("Rst", K_RESTORE), KA("D8", A_DISK),
};
static const osk_key_t r2[] = {                 /* 28+28+108+36+28 = 228 px */
    K("Run", K_STOP), KA("Lck", A_LOCK), K("A", 10), K("S", 13), K("D", 18), K("F", 21), K("G", 26),
    K("H", 29), K("J", 34), K("K", 37), K("L", 42), K(":", 45), K(";", 50), K("=", 53),
    K("Ret", K_RETURN),
};
static const osk_key_t r3[] = {                 /* 20+28+84+36+28+48+12 = 256 px */
    KA("C=", A_CBM), KA("Shf", A_SHIFT), K("Z", 12), K("X", 23), K("C", 20), K("V", 31), K("B", 28),
    K("N", 39), K("M", 36), K(",", 47), K(".", 44), K("/", 55), K("Spc", K_SPACE),
    KS("\x18", K_DOWN), K("\x19", K_DOWN), KS("\x1B", K_RIGHT), K("\x1A", K_RIGHT), KA("X", A_CLOSE),
};

typedef struct {
    const osk_key_t *keys;
    uint8_t n;
} osk_row_t;

#define ROW(a)  { (a), (uint8_t)(sizeof(a) / sizeof((a)[0])) }
#define ROWS    4
static const osk_row_t layout[ROWS] = { ROW(r0), ROW(r1), ROW(r2), ROW(r3) };

static int key_w(const osk_key_t *k) { return (int)strlen(k->label) * 8 + 4; }

static int key_x(int r, int c)
{
    int x = 0;
    for (int i = 0; i < c; i++) x += key_w(&layout[r].keys[i]);
    return x;
}

/* ------------------------------------------------------------------- state */

enum { MODE_OFF, MODE_KBD, MODE_DISK };

#define W           320
#define BAND        20
#define PIC_ROWS    200
#define TOP_Y0      2
#define TOP_Y1      11
#define BOT_Y0      (BAND + PIC_ROWS + 1)
#define BOT_Y1      (BAND + PIC_ROWS + 10)

#define REPEAT_DELAY_MS 400u
#define REPEAT_RATE_MS  90u
#define MIN_DOWN_MS     150u                /* DosAT: a 50 ms tap fell between two scans */

#define STICKY_SHIFT    1u
#define STICKY_LOCK     2u                  /* with SHIFT: it stays */
#define STICKY_CBM      4u
#define STICKY_CTRL     8u

volatile uint32_t osk_mode, osk_presses, osk_row_px_max, osk_row_overflow;

static const uint8_t *font;                 /* the character ROM's upper/lower case set */
static uint8_t row, col, sticky;
static uint32_t prev, hold_dir, repeat_at, down_ms;
static uint8_t up[4], up_n;                 /* keys to let go when A is */
static uint8_t disk_n, disk_sel;
static char toast[41];
static uint16_t toast_frames;

static void release(void)
{
    for (unsigned i = 0; i < up_n; i++) cbm_key(up[i], false);
    up_n = 0;
}

static void set_mode(uint32_t m)
{
    if (m == osk_mode) return;
    release();
    osk_mode = m;
    prev = ~0u;                             /* the press that did it is still down */
    sticky = 0;
    hold_dir = 0;
}

void osk_reset(void)
{
    up_n = 0;
    sticky = 0;
    hold_dir = 0;
    prev = ~0u;
}

void osk_init(const uint8_t *chargen)
{
    font = chargen ? chargen + 0x800 : NULL;
    osk_row_px_max = 0;
    osk_row_overflow = 0;
    for (int r = 0; r < ROWS; r++) {
        int w = key_x(r, layout[r].n);
        if ((uint32_t)w > osk_row_px_max) osk_row_px_max = (uint32_t)w;
        if (w > W) osk_row_overflow = 1;
    }
    osk_mode = MODE_OFF;
    row = col = sticky = 0;
    up_n = 0;
}

bool osk_visible(void) { return osk_mode != MODE_OFF; }

void osk_toggle(void) { set_mode(osk_mode == MODE_OFF ? MODE_KBD : MODE_OFF); }

void osk_toast(const char *s) { osk_toast_for(s, 75); }

void osk_toast_for(const char *s, int frames)
{
    size_t n = strlen(s);
    if (n > sizeof toast - 1) n = sizeof toast - 1;
    memcpy(toast, s, n);
    toast[n] = 0;
    toast_frames = (uint16_t)frames;
}

/* ----------------------------------------------------------------- drawing */

#define RGB(r, g, b)    (uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3))
#define C_BLACK         RGB(0, 0, 0)
#define C_BLUE          RGB(0x00, 0x00, 0xAA)
#define C_GREEN         RGB(0x00, 0xAA, 0x00)
#define C_RED           RGB(0xAA, 0x00, 0x00)
#define C_YELLOW        RGB(0xFF, 0xFF, 0x55)
#define C_WHITE         RGB(0xFF, 0xFF, 0xFF)

/* the cursor caps' arrows: up, down, right, left (0x18-0x1B), bit 7 leftmost */
static const uint8_t arrows[4][8] = {
    { 0x18, 0x3C, 0x7E, 0x18, 0x18, 0x18, 0x18, 0x00 },
    { 0x18, 0x18, 0x18, 0x18, 0x7E, 0x3C, 0x18, 0x00 },
    { 0x08, 0x0C, 0xFE, 0xFF, 0xFE, 0x0C, 0x08, 0x00 },
    { 0x10, 0x30, 0x7F, 0xFF, 0x7F, 0x30, 0x10, 0x00 },
};

/* an ASCII label character's 8 bytes in the upper/lower case set */
static const uint8_t *glyph(char c)
{
    static const uint8_t blank[8];
    if (c >= 0x18 && c <= 0x1B) return arrows[c - 0x18];
    if (!font) return blank;
    int s;
    if (c >= 'a' && c <= 'z') s = c - 'a' + 1;
    else if (c >= 'A' && c <= 'Z') s = c - 'A' + 65;
    else if (c == '@') s = 0;
    else if (c == '[') s = 27;
    else if (c == '\\') s = 28;             /* the pound */
    else if (c == ']') s = 29;
    else if (c == '^') s = 30;              /* the up arrow key */
    else if (c == '_') s = 31;              /* the left arrow key */
    else if (c >= 0x20 && c <= 0x3F) s = c;
    else s = 0x3F;
    return font + s * 8;
}

static void fill(uint16_t *fb, int x, int y, int w, int h, uint16_t c)
{
    for (int r = 0; r < h; r++) {
        uint16_t *p = fb + (y + r) * W + x;
        for (int i = 0; i < w; i++) p[i] = c;
    }
}

static void draw_glyph(uint16_t *fb, int x, int y, char ch, uint16_t fg, uint16_t bg)
{
    if (x < 0 || x + 8 > W) return;
    const uint8_t *g = glyph(ch);
    for (int r = 0; r < 8; r++) {
        uint16_t *p = fb + (y + r) * W + x;
        uint8_t bits = g[r];
        for (int c = 0; c < 8; c++) p[c] = (bits & (0x80 >> c)) ? fg : bg;
    }
}

static void draw_text(uint16_t *fb, int x, int y, const char *s, uint16_t fg, uint16_t bg)
{
    for (; *s; s++, x += 8) draw_glyph(fb, x, y, *s, fg, bg);
}

/* 0 not latched, 1 for the next key (green), 2 locked (red) */
static int latched(const osk_key_t *k)
{
    switch (k->act) {
    case A_SHIFT: return (sticky & STICKY_SHIFT) ? 1 + ((sticky & STICKY_LOCK) != 0) : 0;
    case A_LOCK: return (sticky & STICKY_LOCK) ? 2 : 0;
    case A_CBM: return (sticky & STICKY_CBM) != 0;
    case A_CTRL: return (sticky & STICKY_CTRL) != 0;
    default: return 0;
    }
}

static void draw_row(uint16_t *fb, int y, int r)
{
    const osk_row_t *rw = &layout[r];
    int x = 0;
    for (int i = 0; i < rw->n; i++) {
        const osk_key_t *k = &rw->keys[i];
        int w = key_w(k);
        uint16_t bg = C_BLUE, fg = C_WHITE;
        int lt = latched(k);
        if (lt) bg = lt == 2 ? C_RED : C_GREEN;
        else if (k->act == A_CLOSE || k->act == A_DISK) bg = C_GREEN;
        if (r == row && i == col) {
            bg = C_YELLOW;
            fg = C_BLACK;
        }
        if (x + w - 1 <= W) fill(fb, x, y, w - 1, 8, bg);
        int gx = x + 2;
        for (const char *c = k->label; *c; c++, gx += 8) draw_glyph(fb, gx, y, *c, fg, bg);
        x += w;
    }
}

bool osk_draw(uint16_t *fb)
{
    if (!fb) return false;
    if (osk_mode == MODE_OFF) {
        if (!toast_frames) return false;
        fill(fb, 0, TOP_Y0, W, 8, C_BLACK);
        draw_text(fb, 0, TOP_Y0, toast, C_WHITE, C_BLACK);
        toast_frames--;
        return true;
    }
    if (osk_mode == MODE_DISK) {
        enum { VIS = 19 };
        fill(fb, 0, 0, W, 240, C_BLACK);
        draw_text(fb, 0, TOP_Y0, "Drive 8 (A insert, B back)", C_YELLOW, C_BLACK);
        int first = (int)disk_sel - VIS / 2;
        if (first > (int)disk_n - VIS) first = (int)disk_n - VIS;
        if (first < 0) first = 0;
        for (int i = 0; i < VIS && first + i < (int)disk_n; i++) {
            int sel = first + i == disk_sel, y = BAND + 6 + i * 10;
            draw_text(fb, 8, y, osk_disk_name(first + i),
                      first + i == osk_disk_current() ? C_YELLOW : C_WHITE, sel ? C_BLUE : C_BLACK);
        }
        if (!disk_n) draw_text(fb, 8, BAND + 6, "No disk images here", C_WHITE, C_BLACK);
        return true;
    }
    fill(fb, 0, 0, W, BAND, C_BLACK);
    fill(fb, 0, BAND + PIC_ROWS, W, BAND, C_BLACK);
    draw_row(fb, TOP_Y0, 0);
    draw_row(fb, TOP_Y1, 1);
    draw_row(fb, BOT_Y0, 2);
    draw_row(fb, BOT_Y1, 3);
    return true;
}

/* ------------------------------------------------------------------- input */

/* the key down, with the latched modifiers first; let go when A is */
static void send(const osk_key_t *k, bool shift)
{
    release();
    if (sticky & STICKY_CTRL) {
        cbm_key(K_CTRL, true);
        up[up_n++] = K_CTRL;
    }
    if (sticky & STICKY_CBM) {
        cbm_key(K_CBM, true);
        up[up_n++] = K_CBM;
    }
    if (shift || (sticky & STICKY_SHIFT)) {
        cbm_key(K_LSHIFT, true);
        up[up_n++] = K_LSHIFT;
    }
    cbm_key(k->key, true);
    up[up_n++] = k->key;
    osk_presses++;
    /* one key uses up the latch -- a locked SHIFT stays */
    sticky &= (sticky & STICKY_LOCK) ? (STICKY_SHIFT | STICKY_LOCK) : 0u;
}

/* up/down: to the cap of the next row nearest the cursor's centre */
static void move_row(int dr)
{
    int cx = key_x(row, col) + key_w(&layout[row].keys[col]) / 2, best = 0, bestd = 1 << 30;
    row = (uint8_t)((row + ROWS + dr) % ROWS);
    for (int c = 0; c < layout[row].n; c++) {
        int m = key_x(row, c) + key_w(&layout[row].keys[c]) / 2, d = m > cx ? m - cx : cx - m;
        if (d < bestd) {
            bestd = d;
            best = c;
        }
    }
    col = (uint8_t)best;
}

/* SHIFT, from its cap or TIME: off -> next key -> locked -> off */
static void shift_step(void)
{
    if (!(sticky & STICKY_SHIFT)) sticky |= STICKY_SHIFT;
    else if (!(sticky & STICKY_LOCK)) sticky |= STICKY_LOCK;
    else sticky &= (uint8_t)~(STICKY_SHIFT | STICKY_LOCK);
}

static void press(void)
{
    const osk_key_t *k = &layout[row].keys[col];
    switch (k->act) {
    case A_KEY: send(k, false); break;
    case A_KEY_SHIFT: send(k, true); break;
    case A_SHIFT: shift_step(); break;
    case A_LOCK:
        if (sticky & STICKY_LOCK) sticky &= (uint8_t)~(STICKY_SHIFT | STICKY_LOCK);
        else sticky |= STICKY_SHIFT | STICKY_LOCK;
        break;
    case A_CBM: sticky ^= STICKY_CBM; break;
    case A_CTRL: sticky ^= STICKY_CTRL; break;
    case A_CLOSE: set_mode(MODE_OFF); break;
    case A_DISK:
        disk_n = (uint8_t)osk_disk_scan();
        disk_sel = 0;
        {
            int cur = osk_disk_current();
            if (cur > 0 && cur < disk_n) disk_sel = (uint8_t)cur;
        }
        set_mode(MODE_DISK);
        break;
    default: break;
    }
}

static void step(uint32_t dir)
{
    uint8_t n = layout[row].n;
    if (dir & OSK_LEFT) col = (uint8_t)((col + n - 1) % n);
    else if (dir & OSK_RIGHT) col = (uint8_t)((col + 1) % n);
    else if (dir & OSK_UP) move_row(-1);
    else if (dir & OSK_DOWN) move_row(1);
}

void osk_input(uint32_t buttons, uint32_t now)
{
    uint32_t went = buttons & ~prev;
    prev = buttons;
    if (!(buttons & (OSK_A | OSK_B)) && now - down_ms >= MIN_DOWN_MS) release();

    if (osk_mode == MODE_DISK) {
        if (went & (OSK_B | OSK_TIME)) {
            set_mode(MODE_KBD);
        } else if ((went & OSK_UP) && disk_n) {
            disk_sel = (uint8_t)((disk_sel + disk_n - 1) % disk_n);
        } else if ((went & OSK_DOWN) && disk_n) {
            disk_sel = (uint8_t)((disk_sel + 1) % disk_n);
        } else if ((went & OSK_A) && disk_n) {
            osk_toast(osk_disk_insert(disk_sel) == 0 ? "Disk inserted" : "Disk error");
            set_mode(MODE_OFF);
        }
        return;
    }

    /* held direction: a step every REPEAT_RATE_MS after REPEAT_DELAY_MS */
    uint32_t dir = buttons & (OSK_UP | OSK_DOWN | OSK_LEFT | OSK_RIGHT);
    if (dir != hold_dir) {
        hold_dir = dir;
        repeat_at = now + REPEAT_DELAY_MS;
    } else if (dir && (int32_t)(now - repeat_at) >= 0) {
        step(dir);
        repeat_at = now + REPEAT_RATE_MS;
    }
    if (!went) return;
    step(went & (OSK_UP | OSK_DOWN | OSK_LEFT | OSK_RIGHT));
    if (went & OSK_A) {
        press();
        down_ms = now;
    }
    if (went & OSK_B) {                     /* the most used key: DEL */
        static const osk_key_t del = K("Del", K_DEL);
        send(&del, false);
        down_ms = now;
    }
    if (went & OSK_TIME) shift_step();      /* the second: SHIFT, sticky */
}
