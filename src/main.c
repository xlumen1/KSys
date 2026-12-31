#include "ksys.h"
#include "acpi/acpi.h"
#include "video/video.h"
#include "terminal/terminal.h"
#include "gdt.h"
#include "idt.h"

struct bootInfo *gBootInfo;

void kmain(struct bootInfo *kbp_bootinfo) {
	gBootInfo = kbp_bootinfo;

	video_init();
	terminal_init();

	gdt_init();
	idt_init();

	if (acpi_validate() && acpi_validateXsdt()) {
		terminal_print("ACPI Validated\n\n");
	} else {
		terminal_print("ACPI Validation Failure\n\n");
	}

	terminal_print(" _______\n");
	terminal_print("< KSys! >\n");
	terminal_print(" -------\n");
	terminal_print("        \\   ^__^\n");
	terminal_print("         \\  (oo)\\_______\n");
	terminal_print("            (__)\\       )\\/\\\n");
	terminal_print("                ||----w |\n");
	terminal_print("                ||     ||\n");

	// __asm__ volatile("sti");

	// Testing code
	__asm__ volatile("int3"); // prints and continues
	__asm__ volatile("ud2");  // print vector six then halt

	for (;;) {} ;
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
