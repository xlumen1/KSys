#include "acpi/apic.h"
#include "acpi/madt.h"
#include "io.h"
#include "mm/phys.h"

static volatile uint32_t *lapic;

static void picDisable() {
    outb(0x20, 0x11);
    outb(0xA0, 0x11); // Begin init
    outb(0x21, 0x20);
    outb(0xA1, 0x28); // Remap to vectors 32-47
    outb(0x21, 0x04);
    outb(0xA1, 0x02); // Cascade wiring
    outb(0x21, 0x01);
    outb(0xA1, 0x01); // 8086 mode
    outb(0x21, 0xFF);
    outb(0xA1, 0xFF); // mask everything
}

static void lapicWrite(uint32_t reg, uint32_t val) { lapic[reg >> 2U] = val; }
static uint32_t lapicRead(uint32_t reg) { return lapic[reg >> 2U]; }

void lapicEoi() { lapicWrite(0xB0, 0); }

static bool_t lapicInit() {
    uint32_t low;
    uint32_t high;

    __asm__ volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(0x1B));
    if (low & (1U << 10U)) {
        return FALSE;
    } // x2APIC mode: MMIO won't work
    low |= 1U << 11U; // Global enable
    __asm__ volatile("wrmsr" : : "a"(low), "d"(high), "c"(0x1B));

    lapic = physToVirt(g_madt.lapic_address);
    lapicWrite(0x80, 0);                     // Accept all priorities
    lapicWrite(0xF0, 0x100U | VEC_SPURIOUS); // Software enable
    return TRUE;
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static void ioApicWrite(uint64_t base, uint32_t reg, uint32_t val) {
    *(volatile uint32_t *)base = reg;
    *(volatile uint32_t *)(base + 0x10) = val;
}

static uint32_t ioApicRead(uint64_t base, uint32_t reg) {
    *(volatile uint32_t *)base = reg;
    return *(volatile uint32_t *)(base + 0x10);
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static bool_t ioApicRoute(uint8_t irq, uint8_t vector) {
    struct IrqRoute route = g_madt.isa[irq];

    for (size_t i = 0; i < g_madt.ioapic_count; i++) {
        struct IoApic *io_apic = &g_madt.ioapics[i];
        uint64_t base = (uint64_t)physToVirt(io_apic->address);
        uint32_t max = (ioApicRead(io_apic->address, 1) >> 16U) & 0xFFU;
        if (route.gsi < io_apic->gsi_base || route.gsi > io_apic->gsi_base + max) {
            continue;
        }

        uint32_t reg = 0x10 + (2 * (route.gsi - io_apic->gsi_base));
        uint32_t low = vector;
        if ((route.flags & 3U) == 3U) {
            low |= 1U << 13U;
        } // Active low
        if ((((uint32_t)route.flags >> 2U) & 3U) == 3U) {
            low |= 1U << 15U;
        } // Level triggered

        ioApicWrite(base, reg + 1, lapicRead(0x20) & 0xFF000000);
        ioApicWrite(base, reg, low); // Unmask
        return TRUE;
    }
    return FALSE;
}

bool_t apicInit(void) {
    if (g_madt.has_pic) {
        picDisable();
    }
    if (!lapicInit()) {
        return FALSE;
    }
    if (!ioApicRoute(1, VEC_KEYBOARD)) {
        return FALSE;
    }
    return TRUE;
}
