#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// NOLINTBEGIN

void *memcpy(void *dest, const void *src, uint32_t n);
void *memset(void *dest, uint8_t c, uint32_t n);
void *memmove(void *dest, const void *src, uint32_t n);

int strncmp(const char *str1, const char *str2, size_t n);

// NOLINTEND

#ifdef __cplusplus
}
#endif
