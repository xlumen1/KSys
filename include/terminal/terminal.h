#pragma once

#include "../ksys.h"
#include "../types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_TERMINAL_BUFFER (1024 * 1024)

struct terminalData {
	uint16_t width;
	uint16_t height;
	size_t size;
	char *data;
	uint16_t cursor_x;
	uint16_t cursor_y;
};

extern struct terminalData gTerminal;

void terminal_init(void);

void terminal_sendchar(char c);
void terminal_print(const char *string);
void terminal_write(const char *string, size_t size);
void terminal_flush();

void terminal_cursor_setpos(uint16_t x, uint16_t y);

uint16_t terminal_cursor_getpos_x();
uint16_t terminal_cursor_getpos_y();

uint16_t terminal_cursor_getpx_x();
uint16_t terminal_cursor_getpx_y();

#ifdef __cplusplus
}
#endif
