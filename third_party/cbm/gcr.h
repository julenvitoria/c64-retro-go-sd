/*
 * Disk images as GCR tracks (see gcr.c).
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "cbm.h"

#define GCR_HALF_TRACKS     84          /* per side: tracks 1-42 and the halves between */

typedef struct gcr_disk {
    char path[256];
    bool wp, g64;
    int sides, tracks;
    /* [side * GCR_HALF_TRACKS + half track]; track t is half track (t - 1) * 2 */
    uint8_t *track[GCR_HALF_TRACKS * 2];
    uint16_t len[GCR_HALF_TRACKS * 2];
    bool dirty[GCR_HALF_TRACKS * 2];
    uint32_t file_off[GCR_HALF_TRACKS * 2];     /* G64 */
    uint8_t *image;                     /* D64/D71: the sectors */
    uint32_t image_size;
#ifdef CBM_LAZY_GCR
    /* Tracks made when the head comes to them (gcr_track()), at most
     * GCR_CACHE at a time: a whole disk as GCR is 252 KB. A track the
     * drive wrote is decoded back into the image as it goes (written[], for
     * gcr_flush()); a G64's track is read from its file, and written back to
     * it as it goes.
     */
    uint8_t *errors;                    /* D64/D71: the error bytes, or NULL */
    uint8_t id[2];                      /* the disk ID, for the headers */
    bool written[GCR_HALF_TRACKS * 2];  /* decoded into the image, not yet in the file */
    int16_t cache[2];                   /* the half tracks made, most recent first; -1 */
#endif
} gcr_disk_t;

bool gcr_load(gcr_disk_t *d, const char *path);
#ifdef CBM_LAZY_GCR
/* half track i's GCR, made now if it is not (NULL: nothing there) */
uint8_t *gcr_track(gcr_disk_t *d, int i);
#endif
void gcr_free(gcr_disk_t *d);
bool gcr_dirty(const gcr_disk_t *d);
bool gcr_flush(gcr_disk_t *d, uint32_t *sectors_written);
bool gcr_create(const char *path, bool d71, const char *name);
#ifdef CBM_STATE
void gcr_state(cbm_state_t *s, gcr_disk_t *d);
#endif
/* A sector's 256 bytes as the head reads them from the GCR now (tracks
 * 1-70: a D71's side 2 is 36-70; a G64's 1-42); false if its header or
 * data block isn't found or is bad
 */
bool gcr_read_sector(const gcr_disk_t *d, int track, int sector, uint8_t *out);
/* A track's sectors and speed zone (3: 21 sectors ... 0: 17): a D71's
 * tracks 36-70 (sides 2) are its second side's 1-35, a single-sided disk's
 * 36-42 are zone 0's
 */
int gcr_sectors(int track, int sides);
int gcr_zone(int track, int sides);
