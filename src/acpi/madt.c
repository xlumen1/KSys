#include "acpi/madt.h"
#include "acpi/acpi.h"
#include "types.h"
#include "util.h"

struct MadtInfo g_madt;

static uint32_t read32(const uint8_t *ptr) {
    uint32_t val;
    memcpy(&val, ptr, 4);
    return val;
}

static bool_t parseEntry(const uint8_t *ptr, const uint8_t *end, uint8_t type, uint8_t len) {
    if (len < 2 || len > end - ptr) {
        return FALSE;
    } // Malformed

    if (type == 0 && len >= 8) { // CPU's local APIC
        if ((read32(ptr + 4U) & 1U) && g_madt.cpu_count < 64U) {
            g_madt.cpu_apic_ids[g_madt.cpu_count++] = ptr[3];
        }

    } else if (type == 1 && len >= 12) { // IO APIC
        if (g_madt.ioapic_count < 8) {
            g_madt.ioapics[g_madt.ioapic_count++] =
                (struct IoApic){ptr[2], read32(ptr + 4), read32(ptr + 8)};
        }

    } else if (type == 2 && len >= 10) { // Interrupt source override
        if (ptr[3] < 16) {
            g_madt.isa[ptr[3]].gsi = read32(ptr + 4);
            memcpy(&g_madt.isa[ptr[3]].flags, ptr + 8, 2);
        }

    } else if (type == 5 && len >= 12) { // LAPIC address
        memcpy(&g_madt.lapic_address, ptr + 4, 8);
    }
    return TRUE;
}

bool_t madtParse() {
    const uint8_t *madt = g_acpi_tables.apic;
    if (!madt) {
        return FALSE;
    }

    uint32_t length = read32(madt + 4);
    if (length < 44) {
        return FALSE;
    }

    g_madt.lapic_address = read32(madt + 36);
    g_madt.has_pic = (read32(madt + 40U) & 1U) != 0U;

    for (int i = 0; i < 16; i++) {
        g_madt.isa[i] = (struct IrqRoute){.gsi = i};
    }

    const uint8_t *ptr = madt + 44;
    const uint8_t *end = madt + length;

    while (end - ptr >= 2) {
        uint8_t type = ptr[0];
        uint8_t len = ptr[1];
        if (!parseEntry(ptr, end, type, len)) {
            return FALSE;
        }
        ptr += len;
    }

    return g_madt.ioapic_count > 0;
}