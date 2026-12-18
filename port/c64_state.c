/* Save states: the core's memory as it is between two frames.

   Everything the emulation is -- the C64, its drive, the disk and what was
   written to it, the SID's queue, this port's own variables -- lives in the
   core's .data and .bss (RAM_EMU) and in its heap's regions (RAM_EMU, DTCM,
   AHB, the ITCM after the code: c64_heap.c). A state is those bytes as they are; loaded, they go back
   where they were, so every pointer from one to another holds. Hence a state
   is for this very build (a CRC of its code, RAM_EMU's and the ITCM's), these
   very regions (their addresses and sizes) and this game (its path): any
   other is refused, untouched. The few pointers into the firmware's memory
   are the caller's to set again after a load (the game's path, the LCD's
   buffers, the sound ring); those into the flash (a tape or a cartridge
   where the firmware maps it) are the caller's to check, in the header.

   The file: the header; then each region (the variables, then the heap's)
   as its holes -- the insides of the heap's free blocks, which nothing
   reads (c64_heap_holes): a count and [start, end) offsets -- and its bytes
   but those; then a CRC32 of all that precedes it. A cartridge game uses a
   fifth of the heap: its state is ~160 KB, not 650, and written in a
   quarter of the time. A load reads the file twice, once for the CRC and
   then into memory (the holes left as they are, free memory): a truncated
   or damaged file must not overwrite a running machine.
   The watchdog (~240 ms) is refreshed every 16 KB. Nothing else may write
   these regions meanwhile: the caller stops the sound's DMA first, which
   reads the ring and writes its tail. */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#include "c64_heap.h"
#include "c64_state.h"

void wdog_refresh(void);

/* the linker's (c64_itcmN.ld): weak, a build without them has no states */
extern char __RAM_EMU_START__[] __attribute__((weak));
extern char __CORE_DATA_START__[] __attribute__((weak));
extern char __CORE_BSS_END__[] __attribute__((weak));
extern char __ITCM_CORE_START__[] __attribute__((weak));
extern char __CORE_ITCM_CODE_END__[] __attribute__((weak));

#define STATE_MAGIC   "C64STATE"
#define STATE_VERSION 2
#define MAX_PARTS     5
#define MAX_HOLES     256               /* a region's holes listed at most (the rest are saved) */
#define STEP          (16 * 1024)

typedef struct {
    char magic[8];
    uint32_t version;
    uint32_t code_crc;                  /* this build's code */
    uint32_t nparts;
    struct { uint32_t base, size; } part[MAX_PARTS];
    c64_state_ext_t ext;                /* the caller's: the game, the flash's pointers */
} head_t;

/* CRC-32 (IEEE), four bits at a time: a 64-byte table, ~10 cycles a byte */
static const uint32_t crc_nib[16] = {
    0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C,
    0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C, 0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C,
};

static uint32_t crc32_add(uint32_t c, const void *p, size_t n)
{
    const uint8_t *b = p;
    c = ~c;
    while (n--) {
        c ^= *b++;
        c = (c >> 4) ^ crc_nib[c & 15];
        c = (c >> 4) ^ crc_nib[c & 15];
    }
    return ~c;
}

static uint32_t code_crc;
static uint32_t holes[2 * MAX_HOLES];       /* a region's holes ([start, end), offsets in the file) */

static uint32_t parts(void **base, size_t *size)
{
    uint32_t n = 0;
    base[n] = __CORE_DATA_START__;
    size[n++] = (size_t)(__CORE_BSS_END__ - __CORE_DATA_START__);
    for (int k = 0; n < MAX_PARTS && c64_heap_region(k, &base[n], &size[n]); k++) n++;
    return n;
}

bool c64_state_init(void)
{
    if (!__RAM_EMU_START__ || !__CORE_DATA_START__ || !__CORE_BSS_END__) return false;
    uintptr_t r0 = (uintptr_t)__RAM_EMU_START__, d0 = (uintptr_t)__CORE_DATA_START__;
    uint32_t c = crc32_add(0, (const void *)r0, d0 - r0);
    /* the ITCM's code: it starts at address 0, so its end says it is there */
    uintptr_t i0 = (uintptr_t)__ITCM_CORE_START__, i1 = (uintptr_t)__CORE_ITCM_CODE_END__;
    if (i1 > i0)
        c = crc32_add(c, (const void *)i0, i1 - i0);
    code_crc = c ? c : 1;
    return true;
}

static void head_now(head_t *h, const c64_state_ext_t *ext)
{
    void *base[MAX_PARTS];
    size_t size[MAX_PARTS];
    memset(h, 0, sizeof *h);
    memcpy(h->magic, STATE_MAGIC, 8);
    h->version = STATE_VERSION;
    h->code_crc = code_crc;
    h->nparts = parts(base, size);
    for (uint32_t k = 0; k < h->nparts; k++) {
        h->part[k].base = (uint32_t)(uintptr_t)base[k];
        h->part[k].size = (uint32_t)size[k];
    }
    h->ext = *ext;
}

static bool put(FILE *f, const void *p, size_t n, uint32_t *crc)
{
    const uint8_t *b = p;
    while (n) {
        size_t k = n < STEP ? n : STEP;
        *crc = crc32_add(*crc, b, k);
        if (fwrite(b, 1, k, f) != k) return false;
        b += k;
        n -= k;
        wdog_refresh();
    }
    return true;
}

bool c64_state_save(const char *path, const c64_state_ext_t *ext)
{
    if (!code_crc) return false;
    head_t h;
    head_now(&h, ext);
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    uint32_t crc = 0;
    bool ok = put(f, &h, sizeof h, &crc);
    for (uint32_t k = 0; ok && k < h.nparts; k++) {
        uint32_t base = h.part[k].base, end = base + h.part[k].size, n = 0;
        if (k > 0) {
            /* the heap's regions, from 1: their holes as offsets */
            n = (uint32_t)c64_heap_holes((int)k - 1, holes, MAX_HOLES);
            for (uint32_t j = 0; j < 2 * n; j++) holes[j] -= base;
        }
        ok = put(f, &n, 4, &crc) && put(f, holes, 8 * n, &crc);
        uint32_t pos = 0;
        for (uint32_t j = 0; ok && j <= n; j++) {
            uint32_t stop = j < n ? holes[2 * j] : end - base;
            ok = put(f, (const void *)(uintptr_t)(base + pos), stop - pos, &crc);
            if (j < n) pos = holes[2 * j + 1];
        }
    }
    ok = ok && fwrite(&crc, 1, 4, f) == 4;
    ok = (fclose(f) == 0) && ok;
    printf("c64: state %s %s\n", ok ? "saved to" : "NOT saved to", path);
    return ok;
}

/* the regions as the file has them: with apply, into memory; without, only
   through the CRC. false: the file is not what a save wrote */
static bool regions(FILE *f, const head_t *h, bool apply, uint32_t *crc)
{
    static uint8_t buf[2048];
    for (uint32_t k = 0; k < h->nparts; k++) {
        uint32_t base = h->part[k].base, size = h->part[k].size, n;
        if (fread(&n, 1, 4, f) != 4 || n > MAX_HOLES || (k == 0 && n)) return false;
        *crc = crc32_add(*crc, &n, 4);
        /* (part 0, the variables, has no holes: holes[] is read after it) */
        if (n && fread(holes, 8, n, f) != n) return false;
        *crc = crc32_add(*crc, holes, 8 * n);
        uint32_t pos = 0;
        for (uint32_t j = 0; j <= n; j++) {
            uint32_t stop = j < n ? holes[2 * j] : size;
            if (stop < pos || stop > size) return false;
            uint32_t left = stop - pos;
            while (left) {
                uint32_t m = left < STEP ? left : STEP;
                if (apply) {
                    if (fread((void *)(uintptr_t)(base + pos), 1, m, f) != m) return false;
                } else {
                    for (uint32_t r = 0; r < m; ) {
                        uint32_t c = m - r < sizeof buf ? m - r : sizeof buf;
                        if (fread(buf, 1, c, f) != c) return false;
                        *crc = crc32_add(*crc, buf, c);
                        r += c;
                    }
                }
                pos += m;
                left -= m;
                wdog_refresh();
            }
            if (j < n) {
                if (holes[2 * j + 1] < holes[2 * j] || holes[2 * j + 1] > size) return false;
                pos = holes[2 * j + 1];
            }
        }
    }
    return true;
}

int c64_state_check(const char *path, const c64_state_ext_t *ext)
{
    if (!code_crc) return C64_STATE_NONE;
    FILE *f = fopen(path, "rb");
    if (!f) return C64_STATE_NONE;
    head_t h, now;
    int r = C64_STATE_OK;
    if (fread(&h, 1, sizeof h, f) != sizeof h) r = C64_STATE_DAMAGED;
    else {
        head_now(&now, ext);
        if (memcmp(h.magic, STATE_MAGIC, 8) || h.version != STATE_VERSION) r = C64_STATE_DAMAGED;
        else if (h.code_crc != now.code_crc) r = C64_STATE_OTHER_BUILD;
        else if (memcmp(&h, &now, sizeof h)) r = C64_STATE_OTHER_GAME;   /* regions, game, flash */
    }
    if (r == C64_STATE_OK) {
        /* the whole file's CRC, before anything is overwritten */
        uint32_t crc = crc32_add(0, &h, sizeof h), stored = 0;
        if (!regions(f, &h, false, &crc) || fread(&stored, 1, 4, f) != 4 || stored != crc)
            r = C64_STATE_DAMAGED;
    }
    fclose(f);
    return r;
}

bool c64_state_load(const char *path)
{
    /* checked by c64_state_check() just before: same build, regions, game */
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    head_t h;
    uint32_t crc = 0;
    bool ok = fread(&h, 1, sizeof h, f) == sizeof h && regions(f, &h, true, &crc);
    fclose(f);
    return ok;
}
