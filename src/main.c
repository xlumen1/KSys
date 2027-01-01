#include "acpi/acpi.h"
#include "acpi/apic.h"
#include "acpi/madt.h"
#include "driver/fs/resfs.h"
#include "driver/keyboard/keyboard.h"
#include "fs/vfs.h"
#include "gdt.h"
#include "idt.h"
#include "ksys.h"
#include "mm/heap.h"
#include "mm/phys.h"
#include "mm/vmm.h"
#include "terminal/terminal.h"
#include "util.h"
#include "video/video.h"
#include <stdint.h>

struct BootInfo *g_boot_info;

static void cursorMove(int delta) {
    struct ChrCoord c = terminalCursorGetpos();
    int w = g_terminal.width;
    int pos = ((int)c.row * w) + (int)c.column + delta;
    if (pos < 0) {
        pos = 0;
    }
    c.row = pos / w;
    c.column = pos % w;
    terminalCursorSetpos(c);
}

static void redraw(const char *buf, size_t from, size_t len, size_t blanks) {
    for (size_t i = from; i < len; i++) {
        terminalSendchar(buf[i]);
    }
    for (size_t i = 0; i < blanks; i++) {
        terminalSendchar(' ');
    }
    cursorMove(-(int)(len - from + blanks));
}

static void getInput(char *buf, size_t max) {
    size_t cur = 0;
    size_t len = 0;
    bool_t was_left = 0;
    bool_t was_right = 0;

    for (;;) {
        __asm__ volatile("cli");
        int c_in = keyboardRead();
        bool_t *keymap = keyboardKeystates();
        bool_t left = keymap[KEY_CURSOR_LEFT];
        bool_t right = keymap[KEY_CURSOR_RIGHT];
        bool_t left_pressed = left && !was_left;
        bool_t right_pressed = right && !was_right;
        was_left = left;
        was_right = right;

        if (left_pressed && cur > 0) {
            cur--;
            cursorMove(-1);
            terminalFlush();
        }
        if (right_pressed && cur < len) {
            cur++;
            cursorMove(1);
            terminalFlush();
        }

        if (c_in < 0) {
            __asm__ volatile("sti; hlt");
            continue;
        }
        __asm__ volatile("sti");
        char chr = (char)c_in;

        if (chr == '\b') {
            if (cur == 0) {
                continue;
            }
            memmove(buf + cur - 1, buf + cur, len - cur);
            cur--;
            len--;
            cursorMove(-1);
            redraw(buf, cur, len, 1);
        } else if (chr == '\n') {
            cursorMove((int)(len - cur));
            terminalSendchar(chr);
            buf[len++] = chr;
            buf[len] = '\0';
            terminalFlush();
            return;
        } else {
            if (len + 1 >= max) {
                continue;
            }
            memmove(buf + cur + 1, buf + cur, len - cur);
            buf[cur] = chr;
            len++;
            terminalSendchar(chr);
            cur++;
            redraw(buf, cur, len, 0);
        }
        terminalFlush();
    }
}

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

    enableNx();
    physInit();

    paddr_t cr3;
    __asm__ volatile("mov %%cr3, %0" : "=r"(cr3));
    heapInit(cr3 & PTE_ADDR);

    printHex("Kmain Virt:", (uint64_t)&kmain);
    printHex("Kmain Real:", virtToPhys((void *)&kmain));

    if (acpiValidate() && acpiValidateXsdt()) {
        terminalPrint("ACPI Validated\n\n");
        acpiInit();
    } else {
        terminalPrint("ACPI Validation Failure\n\n");
        kernelPanicBasic();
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

    vfsInit();
    vfsMount("/", resfsGet());

    char *cmd = kmalloc(256);
    memset(cmd, 0, 256);
    char *rout = kmalloc(256);

    int mode = 0; // 0: cmd, 1: write

    for (;;) {
        terminalPrint("# ");
        getInput(cmd, 255);

        if (mode == 0) {
            if (cmd[0] == 'w') {
                mode = 1;
            } else if (cmd[0] == 'r') {
                int fd = vfsOpen("/res", VFS_O_RDONLY);
                vfsRead(fd, rout, 256);
                vfsClose(fd);
                terminalPrint(rout);
            }
        } else if (mode == 1) {
            int fd = vfsOpen("/res", VFS_O_WRONLY);
            vfsWrite(fd, cmd, 256);
            vfsClose(fd);
            mode = 0;
        }
        
        memset(cmd, 0, 256);
    }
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

    __builtin_unreachable();
}
