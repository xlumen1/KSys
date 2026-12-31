#pragma once

#include "acpi.h"

#ifdef __cplusplus
extern "C" {
#endif

struct ioapic { uint8_t id; uint32_t address; uint32_t gsi_base; };
struct irq_route { uint32_t gsi; uint16_t flags; };

struct madt_info {
    uint64_t lapic_address;
    bool_t has_pic;
    uint8_t cpu_apic_ids[64];
    size_t cpu_count;
    struct ioapic ioapics[8];
    size_t ioapic_count;
    struct irq_route isa[16];
};

extern struct madt_info gMadt;
bool_t madt_parse(void);

#ifdef __cplusplus
}
#endif
