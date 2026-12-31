#pragma once

#ifdef __cplusplus
extern "C" {
#endif

void keyboard_init(void);
int keyboard_read(void); // next character, or -1 if none

#ifdef __cplusplus
}
#endif