#pragma once

#include "video/video.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_TERMINAL_BUFFER (1024 * 1024)

struct TerminalData {
    uint16_t width;
    uint16_t height;
    size_t size;
    char *data;
    struct ChrCoord cursor;
};

// NOLINTNEXTLINE
extern struct TerminalData g_terminal;

void terminalInit(void);

void terminalSendchar(char chr);
void terminalPrint(const char *str);
void terminalWrite(const char *string, size_t size);
void terminalFlush(void);

void terminalCursorSetpos(struct ChrCoord coord);

struct ChrCoord terminalCursorGetpos(void);
struct PixelCoord terminalCursorGetPosPx(void);

#ifdef __cplusplus
}
#endif
