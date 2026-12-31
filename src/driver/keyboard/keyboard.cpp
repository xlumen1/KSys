#include "types.h"
#include "idt.h"
#include "acpi/apic.h"
#include "driver/keyboard.h"
#include "io.h"

namespace {

class Ps2Keyboard {
public:
    void init() {
        irq_register(VEC_KEYBOARD, &Ps2Keyboard::irq, this);
        
        wait_write(); outb(0x64, 0x20); // Read config byte
        while (!(inb(0x64) & 1)) {}
        uint8_t config = inb(0x60) | 0x41;  // IRQ1 on, translate to set 1
        wait_write(); outb(0x64, 0x60);
        wait_write(); outb(0x60, config);

        while (inb(0x64) & 1) inb(0x64); // Drain stale bytes
    }

    int read() {
        if (head_ == tail_) return -1;
        char c = buffer_[tail_ % Size];
        tail_ = tail_ + 1;
        return c;
    }

private:
    static constexpr uint32_t Size = 128;

    static void irq(void *self) { static_cast<Ps2Keyboard *>(self)->handle(); }
    static void wait_write() { while (inb(0x64) & 2) {} }

    void handle() {
        static constexpr char normal[] =
            "\0\x1b" "1234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ";
        static constexpr char shifted[] =
            "\0\x1b" "!@#$%^&*()_+\b\tQWERTYUIOP{}\n\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";
        
        uint8_t code = inb(0x60);
        if (code == 0xE0) { extended_ = true; return; }
        if (extended_) { extended_ = false; return; } // ignore extended keys

        bool released = code & 0x80;
        code &= 0x7F;

        if (code == 0x2A) { lshift_ = !released; return; }
        if (code == 0x36) { rshift_ = !released; return; }
        if (released || code >= sizeof(normal) - 1) return;

        char c = (lshift_ || rshift_) ? shifted[code] : normal[code];
        if (c && head_ - tail_ < Size) {
            buffer_[head_ % Size] = c;
            head_ = head_ + 1;
        }
    }

    volatile char buffer_[Size] = {};
    volatile uint32_t head_ = 0, tail_ = 0;
    bool extended_ = false, lshift_ = false, rshift_ = false;
};

Ps2Keyboard keyboard;

}

extern "C" void keyboard_init() { keyboard.init(); }
extern "C" int keyboard_read() { return keyboard.read(); }
