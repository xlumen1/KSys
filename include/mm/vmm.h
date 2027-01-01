#pragma once
#include "mm/common.h"
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PTE_P 1ULL
#define PTE_W (1ULL << 1U)
#define PTE_U (1ULL << 2U)
#define PTE_PWT (1ULL << 3U)
#define PTE_PCD (1ULL << 4U)
#define PTE_A (1ULL << 5U)
#define PTE_D (1ULL << 6U)
#define PTE_PS (1ULL << 7U)
#define PTE_G (1ULL << 8U)
#define PTE_NX (1ULL << 63U)

#define PTE_ADDR 0x000FFFFFFFFFF000ULL
#define PTE_FLAGS (PTE_W | PTE_U | PTE_PWT | PTE_PCD | PTE_G | PTE_NX)

#define MSR_EFER 0xC0000080U
#define EFER_NXE (1ULL << 11U)

bool_t vmmMapPage(uint64_t pml4, vaddr_t virt, paddr_t phys, uint64_t flags);
bool_t vmmUnmapPage(uint64_t pml4, vaddr_t virt, paddr_t *old_phys);
bool_t vmmProtectPage(uint64_t pml4, vaddr_t virt, uint64_t flags);

static inline uint64_t rdmsr(uint32_t msr) {
    uint32_t low;
    uint32_t high;
    __asm__ volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(msr));
    return ((uint64_t)high << 32U) | low;
}

static inline void wrmsr(uint32_t msr, uint64_t value) {
    __asm__ volatile("wrmsr" ::"c"(msr), "a"((uint32_t)value), "d"((uint32_t)(value >> 32U)));
}

static inline void enableNx(void) { wrmsr(MSR_EFER, rdmsr(MSR_EFER) | EFER_NXE); }

#ifdef __cplusplus
}
#endif
