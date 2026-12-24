/* The machine's state (CBM_STATE): what a save state keeps, to go on from
   it later.

   Each module hands over its values one at a time (vic_state(),
   sid_state(), drives_state() ...), the same function saving them and
   loading them. No address is kept, nor any structure as the compiler lays
   it out: a state does not depend on where a build, a firmware or a
   session puts things -- the PC's runner loads the console's. What follows
   from the rest is made again: the memory map, the next event, the
   frames' lines. What the session has anyway is not kept: the ROMs, the
   tape's or the cartridge's image. The disk is, with what the game wrote
   on it. The C64 only, not the C128.

   The file, every number little-endian:

     "C64STATE", the format (3: up to v0.1.6 it was 2, the core's memory
     as it was);
     chunks: four letters, a version, the length of what follows, and the
     module's values in the order its function has them;
     the last chunk, "END ": the CRC-32 of all before its value.

   A module that comes to keep something else says so in its version (the
   table below), and when it loads an older one (state_version()) gives the
   new value what it had then: states outlive this build. A chunk this
   build does not know, or a newer version of one, is refused. So is a file
   cut short or changed, and another game's, all of it before anything of
   the machine is touched. */
#include <stdio.h>
#include <string.h>
#include "cbm_internal.h"

#ifdef CBM_STATE

#define MAGIC       "C64STATE"
#define FORMAT      3
#define STEP        (16 * 1024)             /* bytes between two calls of busy() */

struct cbm_state {
    FILE *f;                                /* NULL: the values only counted and summed */
    bool loading, ok;
    uint32_t version;                       /* the chunk's */
    uint32_t n;                             /* saving: the chunk's bytes so far; loading: those left */
    uint32_t crc;
    void (*busy)(void);
};

/* ---- For the modules (cbm_internal.h) ---- */

/* CRC-32 (IEEE), four bits at a time: a 64-byte table, ~10 cycles a byte */
static uint32_t crc32(uint32_t c, const void *p, uint32_t n)
{
    static const uint32_t t[16] = {
        0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C,
        0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C, 0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C,
    };
    const uint8_t *b = p;
    c = ~c;
    while (n--) {
        c ^= *b++;
        c = (c >> 4) ^ t[c & 15];
        c = (c >> 4) ^ t[c & 15];
    }
    return ~c;
}

bool state_loading(const cbm_state_t *s)
{
    return s->loading;
}

uint32_t state_version(const cbm_state_t *s)
{
    return s->version;
}

void state_fail(cbm_state_t *s)
{
    s->ok = false;
}

bool state_ok(const cbm_state_t *s)
{
    return s->ok;
}

void state_bytes(cbm_state_t *s, void *p, uint32_t n)
{
    if (!s->ok || (s->loading && n > s->n)) {
        s->ok = false;
        return;
    }
    s->n = s->loading ? s->n - n : s->n + n;
    for (uint8_t *b = p; n && s->ok; ) {
        uint32_t k = n < STEP ? n : STEP;
        if (s->loading) {
            s->ok = fread(b, 1, k, s->f) == k;
        } else {
            s->crc = crc32(s->crc, b, k);
            s->ok = s->f == NULL || fwrite(b, 1, k, s->f) == k;
        }
        b += k;
        n -= k;
        if (s->busy) {
            s->busy();
        }
    }
}

/* ---- The chips more than one module has ---- */

/* (until, stop_pc and the pages: set before every run, or by the map) */
void m6502_state(cbm_state_t *s, m6502_t *c)
{
    STATE(s, c->pc);
    STATE(s, c->a);
    STATE(s, c->x);
    STATE(s, c->y);
    STATE(s, c->s);
    STATE(s, c->p);
    STATE(s, c->cycles);
    STATE(s, c->stall_from);
    STATE(s, c->irq);
    STATE(s, c->nmi_pending);
    STATE(s, c->nmi_cycle);
    STATE(s, c->jammed);
    STATE(s, c->irq_seen);
    STATE(s, c->poll_i);
    STATE(s, c->poll_cycle);
    STATE(s, c->hijack_cycle);
}

void cia_state(cbm_state_t *s, cia_t *c)
{
    STATE(s, c->pra);
    STATE(s, c->prb);
    STATE(s, c->ddra);
    STATE(s, c->ddrb);
    for (int i = 0; i < 2; i++) {
        cia_timer_t *t = &c->t[i];
        STATE(s, t->counter);
        STATE(s, t->latch);
        STATE(s, t->last);
        STATE(s, t->load_at);
        STATE(s, t->before);
        STATE(s, t->before_counts);
        STATE(s, t->zero_at);
        STATE(s, t->counting);
        STATE(s, t->toggle);
        STATE(s, t->load_underflow_at);
        STATE(s, t->oneshot_before);
        STATE(s, t->control_at);
        STATE(s, t->stop_at);
    }
    STATE(s, c->b_events);
    STATE(s, c->b_event_n);
    STATE(s, c->b_event_checked);
    STATE(s, c->cr);
    STATE(s, c->icr);
    STATE(s, c->imr);
    STATE(s, c->irq);
    STATE(s, c->tod);
    STATE(s, c->alarm);
    STATE(s, c->latch);
    STATE(s, c->tod_latched);
    STATE(s, c->tod_stopped);
    STATE(s, c->tod_ticks);
    STATE(s, c->sdr);
    STATE(s, c->sdr_bits);
    STATE(s, c->irq_at);
    STATE(s, c->irq_time);
    STATE(s, c->next_event);
}

/* ---- The file ---- */

static const cbm_state_opts_t *opts;        /* the caller's, while saving or loading */

/* The game a state is of: its path, and its file's size */
typedef struct {
    char path[256];
    uint32_t size;
} game_t;

static void game_now(game_t *g)
{
    memset(g, 0, sizeof(*g));
    if (opts->game) {
        snprintf(g->path, sizeof(g->path), "%s", opts->game);
    }
    g->size = opts->game_size;
}

static void game_state(cbm_state_t *s)
{
    game_t g;                               /* (loading: check() has looked at it) */
    game_now(&g);
    STATE(s, g.path);
    STATE(s, g.size);
}

static void front_state(cbm_state_t *s)
{
    if (opts->front) {
        opts->front(s);
    }
}

typedef struct {
    char id[5];
    uint8_t version;
    void (*values)(cbm_state_t *s);
} module_t;

static const module_t modules[] = {
    { "GAME", 1, game_state },
    { "MACH", 1, machine_state },           /* the 6510, the RAM, the CIAs */
    { "VIC ", 1, vic_state },
    { "SID ", 1, sid_state },
    { "KEYS", 1, input_state },
    { "CART", 1, cart_state },
#ifdef CBM_TAPE
    { "TAPE", 1, tape_state },
#endif
    { "DRIV", 1, drives_state },            /* and their disks */
    { "MAIN", CBM_STATE_FRONT, front_state },
};
#define MODULES     (int)(sizeof(modules) / sizeof(modules[0]))

typedef struct {
    char id[4];
    uint32_t version, size;
} chunk_t;

static const module_t *module_of(const chunk_t *c)
{
    for (int i = 0; i < MODULES; i++) {
        if (memcmp(modules[i].id, c->id, 4) == 0) {
            return &modules[i];
        }
    }
    return NULL;
}

static void put_all(cbm_state_t *s)
{
    uint32_t format = FORMAT;
    state_bytes(s, (void *)MAGIC, 8);
    STATE(s, format);
    chunk_t c;
    for (int i = 0; i < MODULES; i++) {
        /* its length: its values gone through once, without the file */
        cbm_state_t count = { .ok = true, .version = modules[i].version, .busy = s->busy };
        modules[i].values(&count);
        memcpy(c.id, modules[i].id, 4);
        c.version = s->version = modules[i].version;
        c.size = count.n;
        state_bytes(s, &c, sizeof(c));
        modules[i].values(s);
    }
    memcpy(c.id, "END ", 4);
    c.version = 1;
    c.size = 4;
    state_bytes(s, &c, sizeof(c));
    uint32_t sum = s->crc;
    STATE(s, sum);
    s->crc = sum;                       /* (with itself after it, it would always come out the same) */
}

bool cbm_state_save(const char *path, const cbm_state_opts_t *o)
{
    if (cbm.cfg.model != CBM_MODEL_C64) {
        return false;
    }
    cbm_state_t s = { .f = fopen(path, "wb"), .ok = true, .busy = o->busy };
    if (s.f == NULL) {
        return false;
    }
    opts = o;
    put_all(&s);
    return (fclose(s.f) == 0) && s.ok;
}

uint32_t cbm_state_crc(void)
{
    static const cbm_state_opts_t none;
    cbm_state_t s = { .ok = true };
    opts = &none;
    put_all(&s);
    return s.crc;
}

/* The whole file gone through, and the machine left alone */
static int check(FILE *f)
{
    static uint8_t buf[1024];
    char magic[8];
    uint32_t format, crc = crc32(0, MAGIC, 8);
    if (fread(magic, 1, 8, f) != 8 || memcmp(magic, MAGIC, 8) != 0 || fread(&format, 1, 4, f) != 4) {
        return CBM_STATE_DAMAGED;
    }
    if (format != FORMAT) {
        return CBM_STATE_OTHER_VERSION;
    }
    crc = crc32(crc, &format, 4);
    int r = CBM_STATE_OK;
    for (;;) {
        chunk_t c;
        if (fread(&c, 1, sizeof(c), f) != sizeof(c)) {
            return CBM_STATE_DAMAGED;
        }
        crc = crc32(crc, &c, sizeof(c));
        if (memcmp(c.id, "END ", 4) == 0) {
            uint32_t sum;
            return fread(&sum, 1, 4, f) == 4 && sum == crc ? r : CBM_STATE_DAMAGED;
        }
        const module_t *m = module_of(&c);
        if (m == NULL || c.version > m->version) {
            r = CBM_STATE_OTHER_VERSION;
        }
        bool first = true;
        while (c.size) {
            uint32_t k = c.size < sizeof(buf) ? c.size : sizeof(buf);
            if (fread(buf, 1, k, f) != k) {
                return CBM_STATE_DAMAGED;
            }
            crc = crc32(crc, buf, k);
            if (first && m && m->values == game_state && opts->game) {
                game_t g;
                game_now(&g);
                if (memcmp(buf, g.path, sizeof(g.path)) != 0 || memcmp(buf + sizeof(g.path), &g.size, 4) != 0) {
                    r = CBM_STATE_OTHER_GAME;
                }
            }
            first = false;
            c.size -= k;
            if (opts->busy) {
                opts->busy();
            }
        }
    }
}

int cbm_state_load(const char *path, const cbm_state_opts_t *o)
{
    if (cbm.cfg.model != CBM_MODEL_C64) {
        return CBM_STATE_NONE;
    }
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return CBM_STATE_NONE;
    }
    opts = o;
    int r = check(f);
    if (r == CBM_STATE_OK) {
        cbm_state_t s = { .f = f, .loading = true, .ok = fseek(f, 12, SEEK_SET) == 0, .busy = o->busy };
        while (s.ok) {
            chunk_t c;
            s.n = sizeof(c);
            state_bytes(&s, &c, sizeof(c));
            const module_t *m = s.ok ? module_of(&c) : NULL;
            if (m == NULL) {
                break;                      /* "END " */
            }
            s.version = c.version;
            s.n = c.size;
            if (m->values == front_state && o->front == NULL) {
                fseek(f, c.size, SEEK_CUR); /* (another front end's) */
                continue;
            }
            m->values(&s);
            s.ok = s.ok && s.n == 0;
        }
        machine_loaded();
        r = s.ok ? CBM_STATE_OK : CBM_STATE_FAILED;
    }
    fclose(f);
    return r;
}

#endif /* CBM_STATE */
