#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

struct BootInfo {
    void *acpiTableAddress;
    struct {
        void *address;
        uint64_t size;

        uint32_t width;
        uint32_t height;

        uint32_t pitch;
        uint16_t bpp;

        uint32_t format;
    } framebuffer;
    struct {
        void *memoryMap;
        uint64_t *memoryMapSize;
        uint64_t *memoryMapDescSize;
        uint32_t *memoryMapDescVersion;
    } memory;
};

struct MemoryDescriptor {
    uint32_t type;
    uint32_t pad;
    uint64_t physicalStart;
    uint64_t virtualStart;
    uint64_t numberOfPages;
    uint64_t attribute;
};

extern struct BootInfo *g_boot_info; // NOLINT(bugprone-dynamic-static-initializers)

void kernelPanicBasic(void);

void cxxInit(void);

#ifdef __cplusplus
}
#endif
