/* The C128's parts, left out of a core that runs a C64 only (NO_C128=1 in
   the Makefile: c128.c, vdc.c and the Z80, 36 KB of code). The C64's code
   still names them, behind its model checks; cbm_init() is always given
   CBM_MODEL_C64 here, so none of these is ever called -- they are what a
   C64 answers if one were. */
#include "cbm_internal.h"

void c128_init(void) {}
void c128_reset(void) {}
void c128_mem_update(void) {}
bool c128_mode(void) { return false; }
bool c128_z80_active(void) { return false; }
uint8_t c128_mmu_read(uint16_t a) { (void)a; return 0xFF; }
void c128_mmu_write(uint16_t a, uint8_t v) { (void)a; (void)v; }
uint8_t c128_page_ff_read(uint16_t a) { (void)a; return 0xFF; }
void c128_page_ff_write(uint16_t a, uint8_t v) { (void)a; (void)v; }
void c128_z80_run(uint64_t until) { (void)until; }
void c128_8502_start(void) {}
uint16_t c128_z80_pc(void) { return 0; }
bool c128_fast_serial_out(void) { return false; }
void c128_fast_in(uint8_t byte) { (void)byte; }

void vdc_init(void) {}
void vdc_reset(void) {}
uint8_t vdc_read(uint16_t a) { (void)a; return 0xFF; }
void vdc_write(uint16_t a, uint8_t v) { (void)a; (void)v; }
void vdc_frame_end(bool shown) { (void)shown; }
uint32_t vdc_signature(void) { return 0; }
