#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static inline void outb(uint16_t port,
                        uint8_t val) { 
    __asm__ volatile("outb %b0, %w1" : : "a"(val), "Nd"(port) : "memory");
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile("inb %w1, %b0" : "=a"(ret) : "Nd"(port) : "memory");
    return ret;
}

#ifdef __cplusplus
}
#endif
