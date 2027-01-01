#include "mm/phys.h"
#include "ksys.h"
#include "mm/common.h"

#define EFI_CONVENTIONAL_MEMORY 7U

static paddr_t free_head = 0;

void physFreeFrame(uint64_t frame) {
    if (!frame || (frame & (PAGE_SIZE - 1))) {
        return;
    }

    *(paddr_t *)physToVirt(frame) = free_head;
    free_head = frame;
}

paddr_t physAllocFrame(void) {
    paddr_t frame = free_head;
    if (frame) {
        free_head = *(paddr_t *)physToVirt(frame);
    }
    return frame;
}

void physInit(void) {
    const uint8_t *map = (const uint8_t *)g_boot_info->memory.map;

    for (uint64_t off = 0; off < g_boot_info->memory.size; off += g_boot_info->memory.descSize) {
        const struct EfiMemoryDescriptor *desc = (const struct EfiMemoryDescriptor *)(map + off);
        if (desc->type != EFI_CONVENTIONAL_MEMORY) {
            continue;
        }

        // Frame 0 is skipped so nulls are actually nulls
        for (uint64_t i = 0; i < desc->numberOfPages; i++) {
            physFreeFrame(desc->physicalStart + (i * PAGE_SIZE));
        }
    }
}
