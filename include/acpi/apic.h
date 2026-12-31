#pragma once
#include "types.h"

#define VEC_KEYBOARD 0x21
#define VEC_SPURIOUS 0xFF

bool_t apic_init(void);
void lapic_eoi(void);