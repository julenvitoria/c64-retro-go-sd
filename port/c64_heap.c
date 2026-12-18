/* The core's heap on the console: TLSF (third_party/tlsf) over what is left
   of RAM_EMU after the core's code and BSS, with DTCM and part of the AHB
   heap and what the ITCM has after the core's code added (c64_main.c).

   The SDK's malloc is the firmware's AHB newlib heap, ~56 KB; the
   emulation needs a few hundred KB at start (the C64's RAM, the ROMs, a
   disk image, a cartridge) and frees a disk's tracks as the head moves,
   which the RAM_EMU bump pool (ram_malloc, no free) cannot serve. TLSF:
   O(1) malloc and free, 4 bytes a block. A request that does not fit
   returns NULL; c64_main.c checks what it allocates, and the emulation
   reports a disk or cartridge it could not read.

   The names malloc/calloc/realloc/free defined here are renamed to core_*
   by the SDK's objcopy step like every call to them, so they meet; the
   Makefile sets GW_CORE_BRIDGE_DISABLE_SDK_MALLOC so the bridge defines
   neither. Blocks are 4-byte aligned on a 32-bit build, which is all a
   Cortex-M7 needs for a double (VLDR/LDRD take any word address). */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define tlsf_assert(x) ((void)0)
#include "../third_party/tlsf/tlsf.c"

#include "c64_heap.h"

static tlsf_t heap;
static size_t heap_size, heap_used, heap_peak;
#define MAX_REGIONS 4
static int nregions;
static void *region_base[MAX_REGIONS];      /* where each region is (save states: c64_state.c) */
static size_t region_size[MAX_REGIONS];
static pool_t region_pool[MAX_REGIONS];
/* for a probe: allocations refused, and the size of the last one */
volatile uint32_t c64_heap_fails, c64_heap_fail_size;

static void *refused(size_t n)
{
    c64_heap_fails++;
    c64_heap_fail_size = (uint32_t)n;
    return NULL;
}

bool c64_heap_init(void *mem, size_t size)
{
    heap = tlsf_create_with_pool(mem, size);
    heap_size = heap ? size : 0;
    heap_used = heap_peak = 0;
    nregions = heap ? 1 : 0;
    region_base[0] = mem;
    region_size[0] = heap ? size : 0;
    if (heap) region_pool[0] = tlsf_get_pool(heap);
    return heap != NULL;
}

static void count(void *p, int sign)
{
    if (!p) return;
    size_t n = tlsf_block_size(p);
    if (sign > 0) {
        heap_used += n;
        if (heap_used > heap_peak) heap_peak = heap_used;
    } else heap_used -= n;
}

bool c64_heap_add(void *mem, size_t size)
{
    if (!heap || !mem || size < 4096 || nregions == MAX_REGIONS) return false;
    pool_t pl = tlsf_add_pool(heap, mem, size);
    if (!pl) return false;
    region_pool[nregions] = pl;
    region_base[nregions] = mem;
    region_size[nregions] = size;
    nregions++;
    heap_size += size;
    return true;
}

void *malloc(size_t n)
{
    if (!heap) return NULL;
    void *p = tlsf_malloc(heap, n ? n : 1);
    if (!p) return refused(n);
    count(p, 1);
    return p;
}

void free(void *p)
{
    if (!p || !heap) return;
    count(p, -1);
    tlsf_free(heap, p);
}

/* tlsf_malloc, not malloc: GCC turns malloc + memset(0) into a call to
   calloc, which here is this function -- an endless tail call */
void *calloc(size_t a, size_t b)
{
    if (!heap || (b && a > SIZE_MAX / b)) return NULL;
    size_t n = a * b;
    void *p = tlsf_malloc(heap, n ? n : 1);
    if (!p) return refused(n);
    count(p, 1);
    memset(p, 0, n);
    return p;
}

void *realloc(void *p, size_t n)
{
    if (!heap) return NULL;
    if (!p) return malloc(n);
    if (!n) { free(p); return NULL; }
    size_t old = tlsf_block_size(p);
    void *q = tlsf_realloc(heap, p, n);
    if (!q) return refused(n);               /* the old block stays, as C says */
    heap_used -= old;
    count(q, 1);
    return q;
}

/* The insides of region k's free blocks, as [start, end) address pairs in
   ascending order, at most max: what a save state leaves out. A free block
   keeps its size before its data, its two free-list links in the data's
   first 8 bytes and, in its last 4, the next block's pointer back to it;
   nothing reads the rest. Only holes of 256 bytes and more. */
typedef struct { uint32_t *pairs; int n, max; } holes_t;

static void hole_of(void *ptr, size_t size, int used, void *user)
{
    holes_t *h = user;
    if (used || size < 8 + 256 + 4 || h->n == h->max) return;
    h->pairs[2 * h->n] = (uint32_t)(uintptr_t)ptr + 8;
    h->pairs[2 * h->n + 1] = (uint32_t)(uintptr_t)ptr + (uint32_t)size - 4;
    h->n++;
}

int c64_heap_holes(int k, uint32_t *pairs, int max)
{
    if (k < 0 || k >= nregions) return 0;
    holes_t h = {pairs, 0, max};
    tlsf_walk_pool(region_pool[k], hole_of, &h);
    return h.n;
}

int c64_heap_region(int k, void **base, size_t *size)
{
    if (k < 0 || k >= nregions) return 0;
    *base = region_base[k];
    *size = region_size[k];
    return 1;
}

void c64_heap_stats(size_t *size, size_t *used, size_t *peak)
{
    *size = heap_size;
    *used = heap_used;
    *peak = heap_peak;
}
