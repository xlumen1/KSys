#include "acpi/madt.h"
#include "acpi/acpi.h"
#include "types.h"
#include "util.h"

struct madt_info gMadt;

static uint32_t read32(const uint8_t *p) {
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}

bool_t madt_parse() {
    const uint8_t *madt = gAcpiTables.apic;
    if (!madt) return FALSE;

    uint32_t length = read32(madt + 4);
    if (length < 44) return FALSE;

    gMadt.lapic_address = read32(madt + 36);
    gMadt.has_pic = (read32(madt + 40) & 1) != 0;

    for (int i = 0; i < 16; i++) {
        gMadt.isa[i] = (struct irq_route){ .gsi = i };
    }

    const uint8_t *p = madt + 44;
    const uint8_t *end = madt + length;

    while (end - p >= 2) {
        uint8_t type = p[0], len = p[1];
        if (len < 2 || len > end - p) return FALSE; // Malformed

        if (type == 0 && len >= 8) { // CPU's local APIC
            if ((read32(p + 4) & 1) && gMadt.cpu_count < 64)
                gMadt.cpu_apic_ids[gMadt.cpu_count++] = p[3];
        } else if (type ==1 && len >= 12) { // IO APIC
            if (gMadt.ioapic_count < 8)
                gMadt.ioapics[gMadt.ioapic_count++] =
                    (struct ioapic) { p[2], read32(p + 4), read32(p + 8) };
        } else if (type == 2 && len >= 10) { // Interrupt source override
            if (p[3] < 16) {
                gMadt.isa[p[3]].gsi = read32(p + 4);
                memcpy(&gMadt.isa[p[3]].flags, p + 8, 2);
            }
        } else if (type == 5 && len >= 12) { // LAPIC address
            memcpy(&gMadt.lapic_address, p + 4, 8);
        }

        p += len;
    }

    return gMadt.ioapic_count > 0;
}