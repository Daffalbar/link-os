#include <stdint.h>
#include <link/keyboard.h>
#include <link/process.h>

// Driver keyboard PS/2 dengan polling. Nanti diganti IRQ1 setelah IDT siap.
namespace {

uint8_t inb(uint16_t port) {
    uint8_t value;
    asm volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

// Scancode set 1, layout US
const char NORMAL[] = "\0\0331234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ";
const char SHIFTED[] = "\0\033!@#$%^&*()_+\b\tQWERTYUIOP{}\n\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";

bool shift = false;
bool extended = false;

}  // namespace

char kbd_getchar() {
    while (true) {
        uint8_t status = inb(0x64);
        if (!(status & 0x01)) {  // belum ada data
            proc_yield();  // beri giliran ke proses lain
            asm volatile("pause");
            continue;
        }

        uint8_t code = inb(0x60);
        if (status & 0x20) continue;  // data dari mouse, abaikan

        if (code == 0xE0) {
            extended = true;
            continue;
        }
        if (extended) {  // tombol panah dan sejenisnya belum dipakai
            extended = false;
            continue;
        }

        if (code == 0x2A || code == 0x36) { shift = true; continue; }
        if (code == 0xAA || code == 0xB6) { shift = false; continue; }
        if (code & 0x80) continue;  // tombol dilepas

        if (code < sizeof(NORMAL) - 1) {
            char c = shift ? SHIFTED[code] : NORMAL[code];
            if (c != '\0') return c;
        }
    }
}
