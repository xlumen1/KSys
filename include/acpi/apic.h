#pragma once
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define VEC_KEYBOARD 0x21
#define VEC_SPURIOUS 0xFF

bool_t apic_init(void);
void lapic_eoi(void);

#ifdef __cplusplus
}
#endif