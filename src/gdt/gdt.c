#include "gdt.h"

struct GdtEntry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_mid;
    uint8_t access;
    uint8_t limit_high : 4;
    uint8_t flags : 4;
    uint8_t base_high;
} __attribute__((packed));

struct TssDesc {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_mid;
    uint8_t access;
    uint8_t limit_high : 4;
    uint8_t flags : 4;
    uint8_t base_high;
    uint32_t base_upper;
    uint32_t : 32; // Cursed Padding
} __attribute__((packed));

struct GdtPtr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

struct Gdt {
    struct GdtEntry entries[5];
    struct TssDesc tss;
} __attribute__((packed, aligned(8)));

struct Tss {
    uint32_t : 32;
    uint64_t rsp[3]; // Stacks use when entering ring 0, 1, 2
    uint64_t : 64;
    uint64_t ist[7];
    uint64_t : 64;
    uint16_t : 16;
    uint16_t iomap_base;
} __attribute__((packed));

_Static_assert(sizeof(struct Tss) == 104, "tss size");
_Static_assert(sizeof(struct GdtEntry) == 8, "gdt_entry size");
_Static_assert(sizeof(struct TssDesc) == 16, "tss_desc size");

static struct Gdt gdt;
static struct GdtPtr gdtr;
static struct Tss tss;
static uint8_t df_stack[16384] __attribute__((aligned(16)));

extern void gdtFlush(struct GdtPtr *);

static void setEntry(int index, uint8_t access, uint8_t flags) {
    gdt.entries[index] = (struct GdtEntry){
        .limit_low = 0xFFFF,
        .limit_high = 0xF,
        .access = access,
        .flags = flags,
    };
}

static void tssInit() {
    uint64_t base = (uint64_t)&tss;

    tss.ist[0] = (uint64_t)df_stack + sizeof(df_stack);
    tss.iomap_base = sizeof(tss);

    gdt.tss = (struct TssDesc){
        .limit_low = sizeof(tss) - 1,
        .base_low = base & 0xFFFFU,
        .base_mid = (base >> 16U) & 0xFFU,
        .access = GDT_ACCESS_SYS_PRESENT | GDT_ACCESS_TYPE_TSS_AVAIL,
        .base_high = (base >> 24U) & 0xFFU,
        .base_upper = base >> 32U,
    };
}

void gdtInit(void) {
    gdt.entries[0] = (struct GdtEntry){0}; // Null

    setEntry(1, GDT_ACCESS_PRESENT | GDT_ACCESS_EXEC | GDT_ACCESS_RW_ENABLE,
             GDT_FLAG_PAGE | GDT_FLAG_SIZE(3U)); // Kernel Code
    setEntry(2, GDT_ACCESS_PRESENT | GDT_ACCESS_RW_ENABLE,
             GDT_FLAG_PAGE | GDT_FLAG_SIZE(3U)); // Kernel Data
    setEntry(3, GDT_ACCESS_PRESENT | GDT_ACCESS_PRIV(3) | GDT_ACCESS_RW_ENABLE,
             GDT_FLAG_PAGE | GDT_FLAG_SIZE(3U)); // User Data
    setEntry(4, GDT_ACCESS_PRESENT | GDT_ACCESS_PRIV(3) | GDT_ACCESS_EXEC | GDT_ACCESS_RW_ENABLE,
             GDT_FLAG_PAGE | GDT_FLAG_SIZE(3U)); // User Code

    gdtr.limit = sizeof(gdt) - 1;
    gdtr.base = (uint64_t)&gdt;

    tssInit();
    gdtFlush(&gdtr);

    __asm__ volatile("ltr %w0"
                     :
                     : "r"((uint16_t)__builtin_offsetof(struct Gdt, tss))); // TSS location in gdt
}
