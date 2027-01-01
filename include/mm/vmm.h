#pragma once
#include "mm/common.h"
#include "types.h"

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

bool_t vmmMapPage(uint64_t pml4, vaddr_t virt, paddr_t phys, uint64_t flags);
bool_t vmmUnmapPage(uint64_t pml4, vaddr_t virt, paddr_t *old_phys);
bool_t vmmProtectPage(uint64_t pml4, vaddr_t virt, uint64_t flags);
