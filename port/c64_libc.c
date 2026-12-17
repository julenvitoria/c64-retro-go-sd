/* What the emulation needs that neither the firmware ABI (through the SDK
   bridge) nor the toolchain's libgcc provides -- what the linker reported
   missing.

   The SID's clock (sid.c: a uint64_t) is read and written with
   __atomic_load_n/__atomic_store_n, as the ESP32 renders sound on another
   core. A Cortex-M7 has no 64-bit atomic access (no LDREXD in ARMv7-M), so
   GCC calls these; on the console the emulation and the sound are one task
   (the DMA interrupt reads only the ring), and a plain access with the
   interrupts held off is atomic enough. */
#include <stdint.h>

static inline uint32_t irq_off(void)
{
    uint32_t m;
    __asm__ volatile("mrs %0, primask\n cpsid i" : "=r"(m)::"memory");
    return m;
}

static inline void irq_restore(uint32_t m)
{
    __asm__ volatile("msr primask, %0" ::"r"(m) : "memory");
}

uint64_t __atomic_load_8(const volatile void *p, int order)
{
    (void)order;
    uint32_t m = irq_off();
    uint64_t v = *(const volatile uint64_t *)p;
    irq_restore(m);
    return v;
}

void __atomic_store_8(volatile void *p, uint64_t v, int order)
{
    (void)order;
    uint32_t m = irq_off();
    *(volatile uint64_t *)p = v;
    irq_restore(m);
}
