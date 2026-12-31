#include "ksys.h"

using ctor = void (*)();
extern "C" ctor __init_array_start[], __init_array_end[]; // NOLINT

extern "C" void cxxInit() {
    for (ctor *ctr = __init_array_start; ctr != __init_array_end; ctr++) {
        (*ctr)();
    }
}

extern "C" void __cxa_pure_virtual() { // NOLINT
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}