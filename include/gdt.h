#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GDT_ACCESS_PRESENT 0x91 // Mark accessed
#define GDT_ACCESS_SYS_PRESENT 0x80
#define GDT_ACCESS_PRIV(l) ((l % 4) << 5)
#define GDT_ACCESS_EXEC 0x08
#define GDT_ACCESS_DATA_DOWN 0x04
#define GDT_ACCESS_CODE_CONF 0x04
#define GDT_ACCESS_RW_ENABLE 0x02

#define GDT_ACCESS_TYPE_LDT 0x02
#define GDT_ACCESS_TYPE_TSS_AVAIL 0x09
#define GDT_ACCESS_TYPE_TSS_BUSY 0x0B

#define GDT_FLAG_PAGE 0x8
// At most 2 (long mode)
#define GDT_FLAG_SIZE(l) (((l & 1) << 1) | (l >> 1))

#define GDT_KERNEL_CODE 0x08
#define GDT_KERNEL_DATA 0x10
#define GDT_USER_DATA	(0x18 | 3) // RPL 3
#define GDT_USER_CODE	(0x20 | 3) // RPL 3
#define GDT_TSS			0x28

void gdt_init(void);

#ifdef __cplusplus
}
#endif
