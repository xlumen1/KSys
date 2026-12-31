#include "terminal/terminal.h"
#include "acpi/apic.h"
#include "io.h"
#include "idt.h"

struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t :32; // Reserved space
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

struct interrupt_frame {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rbp, rdi, rsi, rdx, rcx, rbx, rax;
    uint64_t vector, error_code;
    uint64_t rip, cs, rflags, rsp, ss; // Pushed by the cpu automaticly
};

static struct { irq_handler_t fn; void *ctx; } irqs[256];

void irq_register(uint8_t vector, irq_handler_t fn, void *ctx) {
    irqs[vector].ctx = ctx;
    irqs[vector].fn = fn;
}

_Static_assert(sizeof(struct idt_entry) == 16, "idt_entry size");

static struct idt_entry idt[256] __attribute__((aligned(16)));
extern const uint64_t isr_table[256];

static void set_gate(int vector, uint64_t handler) {
    idt[vector] = (struct idt_entry) {
        .offset_low  = handler & 0xFFFF,
        .selector    = 0x08, // Kernel code segment  TODO: Move segment numbers into gdt header for use in other places
        .type_attr   = 0x8E, // present, DPT 0, interrupt gate
        .offset_mid  = (handler >> 16) & 0xFFFF,
        .offset_high = handler >> 32
    };
}

// This is temporary until I have actual handling
static void print_hex(const char *label, uint64_t value) {
	char buf[19] = "0x";
	for (int i = 0; i < 16; i++)
		buf[2 + i] = "0123456789ABCDEF"[(value >> (60 - 4 * i)) & 0xF];
	buf[18] = '\0';
	terminal_print(label);
	terminal_print(buf);
	terminal_print("\n");
}

void isr_handler(struct interrupt_frame *f) {
    if (f->vector == VEC_SPURIOUS) return; // No EOI for spurious

    if (f->vector >= 32 && irqs[f->vector].fn) {
        irqs[f->vector].fn(irqs[f->vector].ctx);
        lapic_eoi();
        return;
    }

    print_hex("Interrupt vector: ", f->vector);
    print_hex("Error code:", f->error_code);
    print_hex("RIP: ", f->rip);

    if (f->vector == 14) { // Page fault: CR2 holds the address
        uint64_t cr2;
        __asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
        print_hex("CR2: ", cr2);
    }

    if (f->vector == 3) // breakpoint is safe to return from
        return;

    for (;;) __asm__ volatile("cli; hlt"); // TODO: Not this
}

void idt_init() {
    for (int i = 0; i < 256; i++) {
        set_gate(i, isr_table[i]);
    }

    idt[8].ist = 1; // Double fault gets its own stack

    struct idt_ptr idtr = { sizeof(idt) - 1, (uint64_t) idt };
    __asm__ volatile("lidt %0" : : "m"(idtr));
}