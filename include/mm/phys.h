#pragma once

#include "ksys.h"
#include <stdint.h>

static inline void *physToVirt(uint64_t phys) {
    return (void *)(uintptr_t)(g_boot_info->hhdmBase + phys);
}

static inline uint64_t virtToPhys(void *virt) { return (uint64_t)virt - g_boot_info->hhdmBase; }

static inline void *physToVirtOrNull(uint64_t phys) { return phys ? physToVirt(phys) : nullptr; }