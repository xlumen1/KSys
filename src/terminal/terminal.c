#include "terminal/terminal.h"

#include "font.h"
#include "util.h"
#include "video/video.h"
#include <stddef.h>

#define MAX_TERMINAL_BUFFER (1024 * 1024)
static char terminal_buffer[MAX_TERMINAL_BUFFER];
static char screen_buffer[MAX_TERMINAL_BUFFER];

static size_t drawn_cursor = 0;

struct TerminalData g_terminal = {
    .width = 0,
    .height = 0,
    .size = 0,
    .data = terminal_buffer,
};

void terminalInit() {
    g_terminal.width = master_framebuffer.width / FONT_WIDTH;
    g_terminal.height = master_framebuffer.height / FONT_HEIGHT;
    g_terminal.size = (size_t)(g_terminal.width * g_terminal.height);
    memset(g_terminal.data, 0, MAX_TERMINAL_BUFFER);
    videoFillRect(
        (struct PixelRect){
            .coord = {.xPos = 0, .yPos = 0},
            .width = master_framebuffer.width,
            .height = master_framebuffer.height,
        },
        (color_t){255, 255, 255});
}

static void terminalDrawCell(size_t i) {
    char chr = g_terminal.data[i];
    size_t column = i % g_terminal.width;
    size_t row = i / g_terminal.width;

    videoFillRect(
        (struct PixelRect){
            .coord = {.xPos = column * FONT_WIDTH, .yPos = row * FONT_HEIGHT},
            .width = FONT_WIDTH,
            .height = FONT_HEIGHT,
        },
        (color_t){255, 255, 255});

    if (chr != '\0') {
        videoPrintChar(chr, (struct ChrCoord){.column = column, .row = row}, (color_t){0, 0, 0});
    }

    screen_buffer[i] = chr;
}

static void terminalDrawCursor(void) {
    struct PixelCoord pos = terminalCursorGetPosPx();

    // 2-pixel underline at the bottom of the cell
    videoFillRect(
        (struct PixelRect){
            .coord = {.xPos = pos.xPos, .yPos = pos.yPos + FONT_HEIGHT - 2},
            .width = FONT_WIDTH,
            .height = 2,
        },
        (color_t){0, 0, 0});
}

void terminalSendchar(char chr) {
    switch (chr) {
    case 0x08: // Backspace
        if (g_terminal.cursor.column > 0) {
            g_terminal
                .data[(g_terminal.cursor.row * g_terminal.width) + --g_terminal.cursor.column] =
                '\0';
        }
        break;
    case 0x0A: // Line Feed
        g_terminal.cursor.column = 0;
        g_terminal.cursor.row++;
        break;
    default:
        g_terminal.data[(g_terminal.cursor.row * g_terminal.width) + g_terminal.cursor.column++] =
            chr;
    }

    if (g_terminal.cursor.column >= g_terminal.width) {
        g_terminal.cursor.row += 1;
    }

    g_terminal.cursor.column = g_terminal.cursor.column % g_terminal.width;

    if (g_terminal.cursor.row == g_terminal.height) {
        memmove(g_terminal.data, g_terminal.data + g_terminal.width,
                g_terminal.width * (g_terminal.height - 1));
        memset(g_terminal.data + ((ptrdiff_t)((g_terminal.height - 1) * g_terminal.width)), 0,
               g_terminal.width);
        g_terminal.cursor.row--;
    }
}

void terminalWrite(const char *str, size_t size) {
    for (size_t i = 0; i < size; i++) {
        terminalSendchar(str[i]);
    }
}

void terminalPrint(const char *string) {
    for (size_t i = 0; string[i] != '\0'; i++) {
        terminalSendchar(string[i]);
    }
    terminalFlush();
}

void terminalFlush() {
    // Erase the old cursor
    terminalDrawCell(drawn_cursor);
    for (size_t i = 0; i < g_terminal.size; i++) {
        if (g_terminal.data[i] != screen_buffer[i]) {
            terminalDrawCell(i);
        }
    }

    terminalDrawCursor();
    drawn_cursor = g_terminal.cursor.row * g_terminal.width + g_terminal.cursor.column;
}

void terminalCursorSetpos(struct ChrCoord coord) { g_terminal.cursor = coord; }

struct ChrCoord terminalCursorGetpos() {
    return (struct ChrCoord){
        .column = 0,
        .row = 0,
    };
}

struct PixelCoord terminalCursorGetPosPx() {
    return (struct PixelCoord){
        .xPos = g_terminal.cursor.column * FONT_WIDTH,
        .yPos = g_terminal.cursor.row * FONT_HEIGHT,
    };
}
