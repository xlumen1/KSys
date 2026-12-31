#include "acpi/apic.h"
#include "acpi/madt.h"
#include "io.h"

static volatile uint32_t *lapic;

static void pic_disable() {
    outb(0x20, 0x11); outb(0xA0, 0x11); // Begin init
    outb(0x21, 0x20); outb(0xA1, 0x28); // Remap to vectors 32-47
    outb(0x21, 0x04); outb(0xA1, 0x02); // Cascade wiring
    outb(0x21, 0x01); outb(0xA1, 0x01); // 8086 mode
    outb(0x21, 0xFF); outb(0xA1, 0xFF); // mask everything
}

static void lapic_write(uint32_t reg, uint32_t v) { lapic[reg >> 2] = v; }
static uint32_t lapic_read(uint32_t reg) { return lapic[reg >> 2]; }

void lapic_eoi() { lapic_write(0xB0, 0); }

static bool_t lapic_init() {
    uint32_t lo, hi;
    __asm__ volatile("rdmsr" : "=a"(lo), "=d"(hi) : "c"(0x1B));
    if (lo & (1 << 10)) return FALSE; // x2APIC mode: MMIO won't work
    lo |= 1 << 11;                    // Global enable
    __asm__ volatile("wrmsr" : : "a"(lo), "d"(hi), "c"(0x1B));

    lapic = (volatile uint32_t *)gMadt.lapic_address;
    lapic_write(0x80, 0); // Accept all priorities
    lapic_write(0xF0, 0x100 | VEC_SPURIOUS); // Software enable
    return TRUE;
}

static void ioapic_write(uint64_t base, uint32_t reg, uint32_t v) {
    *(volatile uint32_t *)base = reg;
    *(volatile uint32_t *)(base + 0x10) = v;
}

static uint32_t ioapic_read(uint64_t base, uint32_t reg) {
    *(volatile uint32_t *)base = reg;
    return *(volatile uint32_t *)(base + 0x10);
}

static bool_t ioapic_route(uint8_t irq, uint8_t vector) {
    struct irq_route r = gMadt.isa[irq];

    for (size_t i = 0; i < gMadt.ioapic_count; i++) {
        struct ioapic *io = &gMadt.ioapics[i];
        uint32_t max = (ioapic_read(io->address, 1) >> 16) & 0xFF;
        if (r.gsi < io->gsi_base || r.gsi > io->gsi_base + max) continue;

        uint32_t reg = 0x10 + 2 * (r.gsi - io->gsi_base);
        uint32_t low = vector;
        if ((r.flags & 3) == 3) low |= 1 << 13; // Active low
        if (((r.flags >> 2) & 3) == 3) low |= 1 << 15; // Level triggered

        ioapic_write(io->address, reg + 1, lapic_read(0x20) & 0xFF000000);
        ioapic_write(io->address, reg, low); // Unmask
        return TRUE;
    }
    return FALSE;
}

static void ps2_enable_irq(void) {
    while (inb(0x64) & 2) {}
    outb(0x64, 0x20); // Read config byte
    while (!(inb(0x64) & 1)) {}
    uint8_t config = inb(0x60) | 1; // Enable IRQ1
    while (inb(0x64) & 2) {}
    outb(0x64, 0x60); // write it back
    while (inb(0x64) & 2) {}
    outb(0x60, config);

    while (inb(0x64) & 1) inb(0x60); // drain stale bytes
}

bool_t apic_init(void) {
    if (gMadt.has_pic) pic_disable();
    if (!lapic_init()) return FALSE;
    if (!ioapic_route(1, VEC_KEYBOARD)) return FALSE;
    ps2_enable_irq();
    return TRUE;
}
