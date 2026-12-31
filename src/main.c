#include "acpi/apic.h"
#include "acpi/madt.h"
#include "driver/keyboard.h"
#include "ksys.h"
#include "acpi/acpi.h"
#include "acpi/madt.h"
#include "video/video.h"
#include "terminal/terminal.h"
#include "gdt.h"
#include "idt.h"
#include "util.h"

struct bootInfo *gBootInfo;

static void print_hex(const char *label, uint64_t value) {
	char buf[19] = "0x";
	for (int i = 0; i < 16; i++)
		buf[2 + i] = "0123456789ABCDEF"[(value >> (60 - 4 * i)) & 0xF];
	buf[18] = '\0';
	terminal_print(label);
	terminal_print(buf);
	terminal_print("\n");
}

void kmain(struct bootInfo *kbp_bootinfo) {
	gBootInfo = kbp_bootinfo;

	video_init();
	terminal_init();

	gdt_init();
	idt_init();

	if (acpi_validate() && acpi_validateXsdt()) {
		terminal_print("ACPI Validated\n\n");
		acpi_init();
	} else {
		terminal_print("ACPI Validation Failure\n\n");
		kernel_panic_basic();
	}

	struct acpi_xsdt_header *xsdt = gAcpiTables.xsdt;
	print_hex("XSDT: ", (uint64_t)xsdt);
	print_hex("MADT: ", (uint64_t)gAcpiTables.apic);
	
	if (xsdt) {
		size_t count = (xsdt->length - sizeof(*xsdt)) / 8;
		for (size_t i = 0; i < count; i++) {
			uint64_t addr;
			memcpy(&addr, (uint8_t *)xsdt + sizeof(*xsdt) + i * 8, 8);
		
			char sig[6] = {0};
			memcpy(sig, (void *)addr, 4);
			sig[4] = ' ';
			print_hex(sig, addr);
		}
	}

	if (!madt_parse()) {
		kernel_panic_basic();
	}

	cxx_init();

	terminal_print(" _______\n");
	terminal_print("< KSys! >\n");
	terminal_print(" -------\n");
	terminal_print("        \\   ^__^\n");
	terminal_print("         \\  (oo)\\_______\n");
	terminal_print("            (__)\\       )\\/\\\n");
	terminal_print("                ||----w |\n");
	terminal_print("                ||     ||\n");

	// Testing code
	// __asm__ volatile("int3"); // prints and continues

	if (!apic_init()) kernel_panic_basic();
	keyboard_init();

	for (;;) {
		__asm__ volatile("cli");
		int c = keyboard_read();
		if (c < 0) {
			__asm__ volatile("sti; hlt");
			continue;
		}

		__asm__ volatile("sti");
		terminal_sendchar(c);
		terminal_flush();
	} ;
}

void kernel_panic_basic() {
	terminal_print(" ________\n");
	terminal_print("< Moops! >\n");
	terminal_print(" --------\n");
	terminal_print("         \\   ^__^\n");
	terminal_print("          \\  (..)\\_______\n");
	terminal_print("             (__)\\       )\\/\\\n");
	terminal_print("                 ||----w |\n");
	terminal_print("                 ||     ||\n\n");

	terminal_print("KERNEL PANIC!");
	__asm__ volatile("hlt");
}
