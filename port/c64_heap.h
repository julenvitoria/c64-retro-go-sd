#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The core's heap (c64_heap.c): size bytes at mem, given once at start */
bool c64_heap_init(void *mem, size_t size);
/* more memory for it (DTCM, AHB): false if refused */
bool c64_heap_add(void *mem, size_t size);
/* the pool's size, the bytes in blocks now and at most so far (TLSF block
   sizes, so a little over what was asked) */
void c64_heap_stats(size_t *size, size_t *used, size_t *peak);
