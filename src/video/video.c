#include "video/video.h"
#include "font.h"
#include "ksys.h"
#include "mm/phys.h"

framebuffer_t master_framebuffer = (framebuffer_t){
    .address = nullptr,
    .bpp = 0,
    .height = 0,
    .width = 0,
    .pitch = 0,
};

colorAdapter_t color_adapter = nullptr;
reverseColorAdapter_t reverse_color_adapter = nullptr;

static uint32_t bgaColoradapter(color_t color) {
    return ((uint32_t)color.r << 16U) | ((uint32_t)color.g << 8U) | ((uint32_t)color.b);
}

static color_t bgaReverseColoradapter(uint32_t color) {
    return (color_t){
        .r = (color >> 16U) & 0xFFU,
        .g = (color >> 8U) & 0xFFU,
        .b = color & 0xFFU,
    };
}

void videoInit() {
    color_adapter = bgaColoradapter;
    reverse_color_adapter = bgaReverseColoradapter;

    master_framebuffer.address = physToVirt(g_boot_info->framebuffer.address);
    master_framebuffer.pitch = g_boot_info->framebuffer.pitch;
    master_framebuffer.bpp = g_boot_info->framebuffer.bpp;
    master_framebuffer.width = g_boot_info->framebuffer.width;
    master_framebuffer.height = g_boot_info->framebuffer.height;
}

static inline void isetp(struct PixelCoord pos, uint32_t color) {
    if (pos.xPos >= master_framebuffer.width || pos.yPos >= master_framebuffer.height) {
        return;
    }

    uint32_t *framebuffer = master_framebuffer.address;
    uint32_t yoff = pos.yPos * (master_framebuffer.pitch / 4);
    framebuffer[yoff + pos.xPos] = color;
}

void videoSetPixel(struct PixelCoord pos, color_t color) {
    uint32_t col = color_adapter(color);

    isetp(pos, col);
}

color_t videoGetPixel(struct PixelCoord pos) {
    if (pos.xPos >= master_framebuffer.width || pos.yPos >= master_framebuffer.height) {
        return (color_t){
            .r = 0,
            .g = 0,
            .b = 0,
        };
    }

    uint32_t *framebuffer = master_framebuffer.address;
    uint32_t yoff = pos.yPos * (master_framebuffer.pitch / 4);
    return reverse_color_adapter(framebuffer[yoff + pos.xPos]);
}

void videoRect(struct PixelRect rect, color_t color) {
    uint32_t col = color_adapter(color);

    for (uint32_t h_pos = 0; h_pos < rect.height; h_pos++) {
        isetp(
            (struct PixelCoord){
                .xPos = rect.coord.xPos + h_pos,
                .yPos = rect.coord.yPos,
            },
            col);

        isetp(
            (struct PixelCoord){
                .xPos = rect.coord.xPos + h_pos,
                rect.coord.yPos + rect.height - 1,
            },
            col);
    }

    for (uint32_t v_pos = 0; v_pos < rect.width; v_pos++) {
        isetp(
            (struct PixelCoord){
                .xPos = rect.coord.xPos,
                .yPos = rect.coord.yPos + v_pos,
            },
            col);

        isetp(
            (struct PixelCoord){
                .xPos = rect.coord.xPos + rect.width - 1,
                .yPos = rect.coord.yPos + v_pos,
            },
            col);
    }
}

void videoFillRect(struct PixelRect rect, color_t color) {
    uint32_t col = color_adapter(color);

    for (uint32_t v_pos = 0; v_pos < rect.height; v_pos++) {
        for (uint32_t h_pos = 0; h_pos < rect.width; h_pos++) {
            isetp(
                (struct PixelCoord){
                    .xPos = rect.coord.xPos + h_pos,
                    .yPos = rect.coord.yPos + v_pos,
                },
                col);
        }
    }
}

void videoPrintChar(char chr, struct ChrCoord pos, color_t color) {
    uint32_t col = color_adapter(color);

    uint32_t base_x = pos.column * FONT_WIDTH;
    uint32_t base_y = pos.row * FONT_HEIGHT;

    for (uint32_t y_pos = 0; y_pos < FONT_HEIGHT; y_pos++) {
        for (uint32_t x_pos = 0; x_pos < FONT_WIDTH; x_pos++) {
            if (FONT_BIT((uint8_t)chr, x_pos, y_pos) != 0) {
                isetp(
                    (struct PixelCoord){
                        .xPos = base_x + x_pos,
                        .yPos = base_y + y_pos,
                    },
                    col);
            }
        }
    }
}

void videoPrint(const char *str, struct ChrCoord pos, color_t color) {
    for (size_t i = 0; str[i] != '\0'; i++) {
        videoPrintChar(str[i],
                       (struct ChrCoord){
                           .column = pos.column + i,
                           .row = pos.row + i,
                       },
                       color);
    }
}

void videoWrite(const char *str, struct ChrCoord pos, color_t color, size_t num) {
    for (size_t i = 0; i < num; i++) {
        videoPrintChar(str[i],
                       (struct ChrCoord){
                           .column = pos.column + i,
                           .row = pos.row + i,
                       },
                       color);
    }
}
