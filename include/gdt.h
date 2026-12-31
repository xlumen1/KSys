#pragma once

#include "types.h"

#define GDT_ACCESS_PRESENT 0x81 // Mark accessed
#define GDT_ACCESS_PRIV(l) ((l % 4) << 5)
#define GDT_ACCESS_NONSYS 0x10
#define GDT_ACCESS_EXEC 0x08
#define GDT_ACCESS_DATA_DOWN 0x04
#define GDT_ACCESS_CODE_CONF 0x04
#define GDT_ACCESS_RW_ENABLE 0x02

#define GDT_KERNEL_CODE 0x08
#define GDT_KERNEL_DATA 0x10
#define GDT_USER_DATA	(0x18 | 3) // RPL 3
#define GDT_USER_CODE	(0x20 | 3) // RPL 3
#define GDT_TSS			0x28

void gdt_init(void);

