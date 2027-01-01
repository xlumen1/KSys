#pragma once

#include "mm/common.h"
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void heapInit(paddr_t pml4);
void *kmalloc(size_t size);
void kfree(void *ptr);

#ifdef __cplusplus
}
#endif
