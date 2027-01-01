#include "acpi/acpi.h"
#include "acpi/apic.h"
#include "acpi/madt.h"
#include "driver/keyboard.h"
#include "gdt.h"
#include "idt.h"
#include "ksys.h"
#include "mm/phys.h"
#include "terminal/terminal.h"
#include "util.h"
#include "video/video.h"
#include <stdint.h>

struct BootInfo *g_boot_info;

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

void kmain(struct BootInfo *kbp_bootinfo) {
    g_boot_info = kbp_bootinfo;

    videoInit();
    terminalInit();

    gdtInit();
    idtInit();

    printHex("Kmain Virt:", (uint64_t)&kmain);
    printHex("Kmain Real:", virtToPhys((void *)&kmain));

    if (acpiValidate() && acpiValidateXsdt()) {
        terminalPrint("ACPI Validated\n\n");
        acpiInit();
    } else {
        terminalPrint("ACPI Validation Failure\n\n");
        kernelPanicBasic();
    }

    struct AcpiXsdtHeader *xsdt = g_acpi_tables.xsdt;
    printHex("XSDT: ", (uint64_t)xsdt);
    printHex("MADT: ", (uint64_t)g_acpi_tables.apic);

    if (xsdt) {
        size_t count = (xsdt->length - sizeof(*xsdt)) / 8;
        for (size_t i = 0; i < count; i++) {
            uint64_t addr;
            memcpy(&addr, (uint8_t *)xsdt + sizeof(*xsdt) + (i * 8), 8);

            char sig[6] = {0};
            memcpy(sig, (void *)addr, 4);
            sig[4] = ' ';
            printHex(sig, addr);
        }
    }

    if (!madtParse()) {
        kernelPanicBasic();
    }

    cxxInit();

    terminalPrint(" _______\n");
    terminalPrint("< KSys! >\n");
    terminalPrint(" -------\n");
    terminalPrint("        \\   ^__^\n");
    terminalPrint("         \\  (oo)\\_______\n");
    terminalPrint("            (__)\\       )\\/\\\n");
    terminalPrint("                ||----w |\n");
    terminalPrint("                ||     ||\n");

    // Testing code
    // __asm__ volatile("int3"); // prints and continues

    if (!apicInit()) {
        kernelPanicBasic();
    }
    keyboardInit();

    for (;;) {
        __asm__ volatile("cli");
        int c_in = keyboardRead();
        if (c_in < 0) {
            bool_t *keymap = keyboardKeystates();
            if (keymap[KEY_CURSOR_LEFT]) {
                struct ChrCoord coord = terminalCursorGetpos();
                coord.column = coord.column > 0 ? coord.column - 1 : 0;
                terminalCursorSetpos(coord);
                terminalFlush();
            }
            if (keymap[KEY_CURSOR_RIGHT]) {
                struct ChrCoord coord = terminalCursorGetpos();
                coord.column =
                    coord.column < g_terminal.width - 1 ? coord.column + 1 : g_terminal.width - 1;
                terminalCursorSetpos(coord);
                terminalFlush();
            }
            if (keymap[KEY_CURSOR_UP]) {
                struct ChrCoord coord = terminalCursorGetpos();
                coord.row = coord.row > 0 ? coord.row - 1 : 0;
                terminalCursorSetpos(coord);
                terminalFlush();
            }
            if (keymap[KEY_CURSOR_DOWN]) {
                struct ChrCoord coord = terminalCursorGetpos();
                coord.row =
                    coord.row < g_terminal.height - 1 ? coord.row + 1 : g_terminal.height - 1;
                terminalCursorSetpos(coord);
                terminalFlush();
            }
            __asm__ volatile("sti; hlt");
            continue;
        }

        __asm__ volatile("sti");
        terminalSendchar((char)c_in);
        terminalFlush();
    };
}

void kernelPanicBasic() {
    terminalPrint(" ________\n");
    terminalPrint("< Moops! >\n");
    terminalPrint(" --------\n");
    terminalPrint("         \\   ^__^\n");
    terminalPrint("          \\  (..)\\_______\n");
    terminalPrint("             (__)\\       )\\/\\\n");
    terminalPrint("                 ||----w |\n");
    terminalPrint("                 ||     ||\n\n");

    terminalPrint("KERNEL PANIC!");
    __asm__ volatile("cli; hlt");
}
