#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GDT_ACCESS_PRESENT 0x91U // Mark accessed
#define GDT_ACCESS_SYS_PRESENT 0x80U
#define GDT_ACCESS_PRIV(l) (((l) % 4U) << 5U)
#define GDT_ACCESS_EXEC 0x08U
#define GDT_ACCESS_DATA_DOWN 0x04U
#define GDT_ACCESS_CODE_CONF 0x04U
#define GDT_ACCESS_RW_ENABLE 0x02U

#define GDT_ACCESS_TYPE_LDT 0x02U
#define GDT_ACCESS_TYPE_TSS_AVAIL 0x09U
#define GDT_ACCESS_TYPE_TSS_BUSY 0x0BU

#define GDT_FLAG_PAGE 0x8U
// At most 2 (long mode)
#define GDT_FLAG_SIZE(l) ((((l) & 1U) << 1U) | ((l) >> 1U))

void gdtInit(void);

#ifdef __cplusplus
}
#endif
