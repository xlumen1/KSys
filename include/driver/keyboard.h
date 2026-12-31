#pragma once

#include "types.h"
#ifdef __cplusplus
extern "C" {
#endif

#define KB_KEYMAP_LEN 0x0200

// NOLINTBEGIN
typedef enum {
    KEY_ESC           = 0x0001,
    KEY_1             = 0x0002,
    KEY_2             = 0x0003,
    KEY_3             = 0x0004,
    KEY_4             = 0x0005,
    KEY_5             = 0x0006,
    KEY_6             = 0x0007,
    KEY_7             = 0x0008,
    KEY_8             = 0x0009,
    KEY_9             = 0x000A,
    KEY_0             = 0x000B,
    KEY_MINUS         = 0x000C,
    KEY_EQUALS        = 0x000D,
    KEY_BACKSPACE     = 0x000E,
    KEY_TAB           = 0x000F,
    KEY_Q             = 0x0010,
    KEY_W             = 0x0011,
    KEY_E             = 0x0012,
    KEY_R             = 0x0013,
    KEY_T             = 0x0014,
    KEY_Y             = 0x0015,
    KEY_U             = 0x0016,
    KEY_I             = 0x0017,
    KEY_O             = 0x0018,
    KEY_P             = 0x0019,
    KEY_LEFT_BRACKET  = 0x001A,
    KEY_RIGHT_BRACKET = 0x001B,
    KEY_ENTER         = 0x001C,
    KEY_LEFT_CONTROL  = 0x001D,
    KEY_A             = 0x001E,
    KEY_S             = 0x001F,
    KEY_D             = 0x0020,
    KEY_F             = 0x0021,
    KEY_G             = 0x0022,
    KEY_H             = 0x0023,
    KEY_J             = 0x0024,
    KEY_K             = 0x0025,
    KEY_L             = 0x0026,
    KEY_SEMICOLON     = 0x0027,
    KEY_SINGLE_QUOTE  = 0x0028,
    KEY_BACKTICK      = 0x0029,
    KEY_LEFT_SHIFT    = 0x002A,
    KEY_BACKSLASH     = 0x002B,
    KEY_Z             = 0x002C,
    KEY_X             = 0x002D,
    KEY_C             = 0x002E,
    KEY_V             = 0x002F,
    KEY_B             = 0x0030,
    KEY_N             = 0x0031,
    KEY_M             = 0x0032,
    KEY_COMMA         = 0x0033,
    KEY_PERIOD        = 0x0034,
    KEY_SLASH         = 0x0035,
    KEY_RIGHT_SHIFT   = 0x0036,
    KEY_KP_STAR       = 0x0037,
    KEY_LEFT_ALT      = 0x0038,
    KEY_SPACE         = 0x0039,
    KEY_CAPSLOCK      = 0x003A,
    KEY_F1            = 0x003B,
    KEY_F2            = 0x003C,
    KEY_F3            = 0x003D,
    KEY_F4            = 0x003E,
    KEY_F5            = 0x003F,
    KEY_F6            = 0x0040,
    KEY_F7            = 0x0041,
    KEY_F8            = 0x0042,
    KEY_F9            = 0x0043,
    KEY_F10           = 0x0044,
    KEY_NUMLOCK       = 0x0045,
    KEY_SCROLL_LOCK   = 0x0046,
    KEY_KP_7          = 0x0047,
    KEY_KP_8          = 0x0048,
    KEY_KP_9          = 0x0049,
    KEY_KP_MINUS      = 0x004A,
    KEY_KP_4          = 0x004B,
    KEY_KP_5          = 0x004C,
    KEY_KP_6          = 0x004D,
    KEY_KP_PLUS       = 0x004E,
    KEY_KP_1          = 0x004F,
    KEY_KP_2          = 0x0050,
    KEY_KP_3          = 0x0051,
    KEY_KP_0          = 0x0052,
    KEY_KP_PERIOD     = 0x0053,

    KEY_F11           = 0x0057,
    KEY_F12           = 0x0058,

    KEY_KP_ENTER      = 0x011C,
    KEY_RIGHT_CONTROL = 0x011D,

    KEY_KP_SLASH      = 0x0135,

    KEY_RIGHT_ALT     = 0x0138,

    KEY_HOME          = 0x0147,
    KEY_CURSOR_UP     = 0x0148,
    KEY_PAGE_UP       = 0x0149,

    KEY_CURSOR_LEFT   = 0x014B,

    KEY_CURSOR_RIGHT  = 0x014D,

    KEY_END           = 0x014F,
    KEY_CURSOR_DOWN   = 0x0150,
    KEY_PAGE_DOWN     = 0x0151,
    KEY_INSERT        = 0x0152,
    KEY_DELETE        = 0x0153,
} keycode_t;
// NOLINTEND

void keyboardInit(void);
int keyboardRead(void); // next character, or -1 if none
bool_t *keyboardKeystates(void);

#ifdef __cplusplus
}
#endif