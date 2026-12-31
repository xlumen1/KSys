#pragma once
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define VEC_KEYBOARD 0x21U
#define VEC_SPURIOUS 0xFFU

bool_t apicInit(void);
void lapicEoi(void);

#ifdef __cplusplus
}
#endif