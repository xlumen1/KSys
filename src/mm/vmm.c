#include "mm/vmm.h"
#include "mm/common.h"
#include "mm/phys.h"
#include "types.h"

static inline void invlPg(vaddr_t virt) {
    __asm__ volatile("invlpg (%0)" : : "r"(virt) : "memory");
}

static bool_t validPage(vaddr_t virt) {
    uint64_t top = virt >> 47U; // bits 63..47 all equal
    return !(virt & 0xFFFU) && (top == 0 || top == 0x1FFFF);
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static uint64_t *walk(paddr_t pml4, vaddr_t virt, bool_t create, uint64_t flags) {
    uint64_t *table = physToVirt(pml4 & PTE_ADDR);

    for (size_t shift = 39; shift > 12; shift -= 9) {
        uint64_t *entry = &table[(virt >> shift) & 0x1FFU];

        if (!(*entry & PTE_P)) {
            if (!create) {
                return nullptr;
            }

            paddr_t frame = physAllocFrame();
            if (!frame) {
                return nullptr;
            }

            uint64_t *next = physToVirt(frame);
            for (int i = 0; i < 512; i++) {
                next[i] = 0;
            }
            *entry = frame | PTE_P | PTE_W;
        } else if (*entry & PTE_PS) {
            return nullptr; // huge page: not handled
        }

        if (create) {
            *entry |= flags & (PTE_W | PTE_U);
        }
        table = physToVirt(*entry & PTE_ADDR);
    }
    return &table[(virt >> 12U) & 0x1FFU];
}

bool_t vmmMapPage(uint64_t pml4, vaddr_t virt, paddr_t phys, uint64_t flags) {
    if (!validPage(virt) || (phys & ~PTE_ADDR)) {
        return FALSE;
    }

    paddr_t *pte = walk(pml4, virt, TRUE, flags);
    if (!pte || (*pte & PTE_P)) {
        return FALSE;
    } // OOM, huge page, or mapped

    *pte = phys | (flags & PTE_FLAGS) | PTE_P;
    invlPg(virt);
    return TRUE;
}

bool_t vmmUnmapPage(uint64_t pml4, vaddr_t virt, paddr_t *old_phys) {
    if (!validPage(virt)) {
        return FALSE;
    }

    paddr_t *pte = walk(pml4, virt, FALSE, 0);
    if (!pte || !(*pte & PTE_P)) {
        return FALSE;
    }

    if (old_phys) {
        *old_phys = *pte & PTE_ADDR;
    }
    *pte = 0;
    invlPg(virt);
    return TRUE;
}

bool_t vmmProtectPage(uint64_t pml4, vaddr_t virt, uint64_t flags) {
    if (!validPage(virt)) {
        return FALSE;
    }

    paddr_t *pte = walk(pml4, virt, FALSE, 0);
    if (!pte || !(*pte & PTE_P)) {
        return FALSE;
    }

    // Tables already exist, so this only widens W/U on the upper levels
    walk(pml4, virt, TRUE, flags);

    *pte = (*pte & (PTE_ADDR | PTE_A | PTE_D)) | (flags & PTE_FLAGS) | PTE_P;
    invlPg(virt);
    return TRUE;
}
