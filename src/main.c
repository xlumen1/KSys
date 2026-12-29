#include "ksys.h"
#include "acpi/acpi.h"
#include "video/video.h"
#include "terminal/terminal.h"
#include "gdt.h"

struct bootInfo *gBootInfo;

void kmain(struct bootInfo *kbp_bootinfo) {
	gBootInfo = kbp_bootinfo;

	video_init();
	terminal_init();

	gdt_init();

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

	for (;;) {} ;
}
