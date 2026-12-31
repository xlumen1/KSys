#pragma once

#include "../types.h"

#ifdef __cplusplus
extern "C" {
#endif

struct IoApic {
    uint8_t id;
    uint32_t address;
    uint32_t gsi_base;
};
struct IrqRoute {
    uint32_t gsi;
    uint16_t flags;
};

struct MadtInfo {
    uint64_t lapic_address;
    bool_t has_pic;
    uint8_t cpu_apic_ids[64];
    size_t cpu_count;
    struct IoApic ioapics[8];
    size_t ioapic_count;
    struct IrqRoute isa[16];
};

extern struct MadtInfo g_madt;
bool_t madtParse(void);

#ifdef __cplusplus
}
#endif
