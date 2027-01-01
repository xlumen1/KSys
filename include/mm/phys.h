#pragma once

#include "ksys.h"
#include "mm/common.h"
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PAGE_SIZE 4096ULL

struct EfiMemoryDescriptor {
    uint32_t type;
    uint32_t pad;
    uint64_t physicalStart;
    uint64_t virtualStart;
    uint64_t numberOfPages;
    uint64_t attribute;
};

static inline void *physToVirt(uint64_t phys) {
    return (void *)(uintptr_t)(g_boot_info->hhdmBase + phys);
}

static inline uint64_t virtToPhys(void *virt) { return (uint64_t)virt - g_boot_info->hhdmBase; }

static inline void *physToVirtOrNull(uint64_t phys) { return phys ? physToVirt(phys) : nullptr; }

void physInit(void);
paddr_t physAllocFrame(void); // returns 0 when OOM
void physFreeFrame(paddr_t frame);

#ifdef __cplusplus
}
#endif
