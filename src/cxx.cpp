#include "ksys.h"

using ctor = void (*)();
extern "C" ctor __init_array_start[], __init_array_end[];

extern "C" void cxx_init() {
    for (ctor *c = __init_array_start; c != __init_array_end; c++) (*c)();
}

extern "C" void __cxa_pure_virtual() {
    for (;;) __asm__ volatile("cli; hlt");
}