#include "idt.h"
#include "acpi/apic.h"
#include "io.h"
#include "terminal/terminal.h"

struct IdtEntry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t : 32; // Reserved space
} __attribute__((packed));

struct IdtPtr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

struct InterruptFrame {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rbp, rdi, rsi, rdx, rcx, rbx, rax;
    uint64_t vector, error_code;
    uint64_t rip, cs, rflags, rsp, ss; // Pushed by the cpu automaticly
};

static struct {
    irq_handler_t func;
    void *ctx;
} irqs[256];

void irqRegister(uint8_t vector, irq_handler_t func, void *ctx) {
    irqs[vector].ctx = ctx;
    irqs[vector].func = func;
}

_Static_assert(sizeof(struct IdtEntry) == 16, "idt_entry size");

static struct IdtEntry idt[256] __attribute__((aligned(16)));
extern const uint64_t ISR_TABLE[256];

static void setGate(int vector, uint64_t handler) {
    idt[vector] = (struct IdtEntry){
        .offset_low = handler & 0xFFFFU,
        .selector = 0x08U,  // Kernel code segment  TODO: Move segment numbers into gdt header for
                            // use in other places
        .type_attr = 0x8EU, // present, DPT 0, interrupt gate
        .offset_mid = (handler >> 16U) & 0xFFFFU,
        .offset_high = handler >> 32U,
    };
}

// This is temporary until I have actual handling
static void printHex(const char *label, uint64_t value) {
    char buf[19] = "0x";
    for (int i = 0; i < 16; i++) {
        buf[2 + i] = "0123456789ABCDEF"[(value >> (60U - (4U * i))) & 0xFU];
    }

    buf[18] = '\0';
    terminalPrint(label);
    terminalPrint(buf);
    terminalPrint("\n");
}

void isrHandler(struct InterruptFrame *frame) {
    if (frame->vector == VEC_SPURIOUS) {
        return;
    } // No EOI for spurious

    if (frame->vector >= 32 && irqs[frame->vector].func) {
        irqs[frame->vector].func(irqs[frame->vector].ctx);
        lapicEoi();
        return;
    }

    printHex("Interrupt vector: ", frame->vector);
    printHex("Error code:", frame->error_code);
    printHex("RIP: ", frame->rip);

    if (frame->vector == 14) { // Page fault: CR2 holds the address
        uint64_t cr2;
        __asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
        printHex("CR2: ", cr2);
    }

    if (frame->vector == 3) {
        return;
    } // breakpoint is safe to return from

    for (;;) {
        __asm__ volatile("cli; hlt");
    } // TODO: Not this
}

void idtInit() {
    for (int i = 0; i < 256; i++) {
        setGate(i, ISR_TABLE[i]);
    }

    idt[8].ist = 1; // Double fault gets its own stack

    struct IdtPtr idtr = {sizeof(idt) - 1, (uint64_t)idt};
    __asm__ volatile("lidt %0" : : "m"(idtr));
}