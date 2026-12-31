#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*irq_handler_t)(void *ctx);
void irq_register(uint8_t vector, irq_handler_t fn, void *ctx);

void idt_init(void);

#ifdef __cplusplus
}
#endif