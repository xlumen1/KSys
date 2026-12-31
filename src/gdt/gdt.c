#include "gdt.h"

struct gdt_entry {
	uint16_t limit_low;
	uint16_t base_low;
	uint8_t base_mid;
	uint8_t access;
	uint8_t limit_high:4;
	uint8_t flags:4;
	uint8_t base_high;
} __attribute__((packed));

struct tss_desc {
	uint16_t limit_low;
	uint16_t base_low;
	uint8_t base_mid;
	uint8_t access;
	uint8_t limit_high:4;
	uint8_t flags:4;
	uint8_t base_high;
	uint32_t base_upper;
	uint32_t :32; // Cursed Padding
} __attribute__((packed));

struct gdt_ptr {
	uint16_t limit;
	uint64_t base;
} __attribute__((packed));

struct gdt {
	struct gdt_entry entries[5];
	struct tss_desc  tss;
} __attribute__((packed, aligned(8)));

struct tss {
	uint32_t :32;
	uint64_t rsp[3]; // Stacks use when entering ring 0, 1, 2
	uint64_t :64;
	uint64_t ist[7];
	uint64_t :64;
	uint16_t :16;
	uint16_t iomap_base;
} __attribute__((packed));

_Static_assert(sizeof(struct tss) == 104, "tss size");
_Static_assert(sizeof(struct gdt_entry) == 8, "gdt_entry size");
_Static_assert(sizeof(struct tss_desc) == 16, "tss_desc size");

static struct gdt gdt;
static struct gdt_ptr gdtr;
static struct tss tss;
static uint8_t df_stack[16384] __attribute__((aligned(16)));

extern void gdt_flush(struct gdt_ptr *);

static void set_entry(int i, uint8_t access, uint8_t flags) {
	gdt.entries[i] = (struct gdt_entry){
		.limit_low = 0xFFFF,
		.limit_high = 0xF,
		.access = access,
		.flags = flags
	};
}

static void tss_init() {
	uint64_t base = (uint64_t)&tss;

	tss.ist[0] = (uint64_t)df_stack + sizeof(df_stack);
	tss.iomap_base = sizeof(tss);

	gdt.tss = (struct tss_desc) {
		.limit_low = sizeof(tss) - 1,
		.base_low  = base & 0xFFFF,
		.base_mid  = (base >> 16) & 0xFF,
		.access = GDT_ACCESS_SYS_PRESENT | GDT_ACCESS_TYPE_TSS_AVAIL,
		.base_high = (base >> 24) & 0xFF,
		.base_upper = base >> 32
	};
}

void gdt_init(void) {
	gdt.entries[0] = (struct gdt_entry){0}; // Null
	
	set_entry(1, GDT_ACCESS_PRESENT | GDT_ACCESS_EXEC | GDT_ACCESS_RW_ENABLE, GDT_FLAG_PAGE | GDT_FLAG_SIZE(3)); // Kernel Code
	set_entry(2, GDT_ACCESS_PRESENT | GDT_ACCESS_RW_ENABLE, GDT_FLAG_PAGE | GDT_FLAG_SIZE(3)); // Kernel Data
	set_entry(3, GDT_ACCESS_PRESENT | GDT_ACCESS_PRIV(3) | GDT_ACCESS_RW_ENABLE, GDT_FLAG_PAGE | GDT_FLAG_SIZE(3)); // User Data
	set_entry(4, GDT_ACCESS_PRESENT | GDT_ACCESS_PRIV(3) | GDT_ACCESS_EXEC | GDT_ACCESS_RW_ENABLE, GDT_FLAG_PAGE | GDT_FLAG_SIZE(3)); // User Code
	
	gdtr.limit = sizeof(gdt) - 1;
	gdtr.base = (uint64_t)&gdt;

	tss_init();
	gdt_flush(&gdtr);

	__asm__ volatile("ltr %w0" : : "r"((uint16_t)__builtin_offsetof(struct gdt, tss))); // TSS location in gdt
}
