#pragma once
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FONT_HEIGHT 8
#define FONT_WIDTH 6

#define FONT_BIT(c, column, row) (FONT_DATA[((uint8_t)(c) * FONT_WIDTH) + (column)] & (1U << (row)))

extern const uint8_t FONT_DATA[];

#ifdef __cplusplus
}
#endif
