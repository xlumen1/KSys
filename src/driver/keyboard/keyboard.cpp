#include "driver/keyboard/keyboard.h"
#include "acpi/apic.h"
#include "idt.h"
#include "io.h"
#include "types.h"

namespace {

class Ps2Keyboard {
  public:
    void init() {
        irqRegister(VEC_KEYBOARD, &Ps2Keyboard::irq, this);

        waitWrite();
        outb(0x64, 0x20); // Read config byte
        while ((inb(0x64) & 1U) == 0U) {
        }
        uint8_t config = inb(0x60) | 0x41U; // IRQ1 on, translate to set 1
        waitWrite();
        outb(0x64, 0x60);
        waitWrite();
        outb(0x60, config);

        while ((inb(0x64) & 1U) != 0) {
            inb(0x64);
        } // Drain stale bytes
    }

    int read() {
        if (m_head == m_tail) {
            return -1;
        }
        char chr = m_buffer[m_tail % SIZE];
        m_tail = m_tail + 1;
        return chr;
    }

    bool_t *keystates() { return reinterpret_cast<bool_t *>(m_keystates); }

  private:
    static constexpr uint32_t SIZE = 128;

    static void irq(void *self) { static_cast<Ps2Keyboard *>(self)->handle(); }
    static void waitWrite() {
        while ((inb(0x64) & 2U) != 0U) {
        }
    }

    void handle() {
        static constexpr char normal[] =
            "\0\x1b"
            "1234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ";
        static constexpr char shifted[] =
            "\0\x1b"
            "!@#$%^&*()_+\b\tQWERTYUIOP{}\n\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";

        uint8_t code = inb(0x60);
        if (code == 0xE0) {
            m_extended = true;
            return;
        }

        bool released = (code & 0x80U) != 0U;
        code &= 0x7FU;

        m_keystates[code | (m_extended ? 0x100U : 0U)] = !released;

        if (m_extended) {
            m_extended = false;
            return;
        }

        if (code == 0x2A) {
            m_lshift = !released;
            return;
        }
        if (code == 0x36) {
            m_rshift = !released;
            return;
        }
        if (released || code >= sizeof(normal) - 1) {
            return;
        }

        char chr = (m_lshift || m_rshift) ? shifted[code] : normal[code];
        if ((chr != 0) && m_head - m_tail < SIZE) {
            m_buffer[m_head % SIZE] = chr;
            m_head = m_head + 1;
        }
    }

    volatile char m_buffer[SIZE] = {};
    volatile uint32_t m_head = 0, m_tail = 0;
    bool m_keystates[KB_KEYMAP_LEN] = {};
    bool m_extended = false, m_lshift = false, m_rshift = false;
};

Ps2Keyboard keyboard;

} // namespace

extern "C" void keyboardInit() { keyboard.init(); }
extern "C" int keyboardRead() { return keyboard.read(); }
extern "C" bool_t *keyboardKeystates() { return keyboard.keystates(); }
