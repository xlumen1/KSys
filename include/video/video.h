#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} color_t;

typedef struct {
    void *address;

    uint32_t width;
    uint32_t height;

    uint32_t pitch;
    uint16_t bpp;
} framebuffer_t;

struct PixelCoord {
    uint32_t xPos;
    uint32_t yPos;
};

struct ChrCoord {
    uint16_t column;
    uint16_t row;
};

struct PixelRect {
    struct PixelCoord coord;
    uint32_t width;
    uint32_t height;
};

typedef uint32_t (*colorAdapter_t)(color_t);
typedef color_t (*reverseColorAdapter_t)(uint32_t);

// NOLINTNEXTLINE
extern framebuffer_t master_framebuffer;

// NOLINTNEXTLINE
extern colorAdapter_t color_adapter;

// NOLINTNEXTLINE
extern reverseColorAdapter_t reverse_color_adapter;

void videoInit(void);

void videoSetPixel(struct PixelCoord pos, color_t color);
color_t videoGetPixel(struct PixelCoord pos);

void videoRect(struct PixelRect rect, color_t color);
void videoFillRect(struct PixelRect rect, color_t color);

void videoPrintChar(char chr, struct ChrCoord pos, color_t color);
void videoPrint(const char *str, struct ChrCoord pos, color_t color);
void videoWrite(const char *str, struct ChrCoord pos, color_t color, size_t num);

#ifdef __cplusplus
}
#endif
