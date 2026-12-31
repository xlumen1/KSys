#pragma once

#ifdef __cplusplus
extern "C" {
#endif

void keyboardInit(void);
int keyboardRead(void); // next character, or -1 if none

#ifdef __cplusplus
}
#endif