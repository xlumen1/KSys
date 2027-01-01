#include "ksys.h"
#include "mm/heap.h"

#include "cxx_new.hpp"

using ctor = void (*)();
extern "C" ctor __init_array_start[], __init_array_end[]; // NOLINT

static void *allocOrHalt(size_t size) {
    void *ptr = kmalloc(size ? size : 1);
    if (ptr != nullptr) {
        return ptr;
    }

    kernelPanicBasic();

    __builtin_unreachable();
}

extern "C" void cxxInit() {
    for (ctor *ctr = __init_array_start; ctr != __init_array_end; ctr++) {
        (*ctr)();
    }
}

// NOLINTBEGIN

void *operator new(size_t size) { return allocOrHalt(size); }
void *operator new[](size_t size) { return allocOrHalt(size); }

void *operator new(size_t size, const std::nothrow_t &) noexcept {
    return kmalloc(size ? size : 1);
}
void *operator new[](size_t size, const std::nothrow_t &) noexcept {
    return kmalloc(size ? size : 1);
}

void operator delete(void *p) noexcept { kfree(p); }
void operator delete[](void *p) noexcept { kfree(p); }
void operator delete(void *p, size_t) noexcept { kfree(p); }
void operator delete[](void *p, size_t) noexcept { kfree(p); }

extern "C" void __cxa_pure_virtual() {
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}

// NOLINTEND