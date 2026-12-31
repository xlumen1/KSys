#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*irq_handler_t)(void *ctx);
void irqRegister(uint8_t vector, irq_handler_t func, void *ctx);

void idtInit(void);

#ifdef __cplusplus
}
#endif