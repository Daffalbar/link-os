#include <stdint.h>
#include <link/timer.h>
#include <link/interrupts.h>
#include <link/terminal.h>

// Frekuensi dasar PIT
#define PIT_FREQUENCY 1193182

// Port PIT
#define PIT_COMMAND 0x43
#define PIT_CHANNEL0 0x40

// Jumlah tick sejak timer aktif
static volatile uint64_t ticks = 0;

// Callback ketika timer berdetak
static void (*tick_callback)() = nullptr;

// Menulis data ke port hardware
static inline void outb(uint16_t port, uint8_t value) {
    asm volatile(
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}

// Handler IRQ0
static void pit_handler() {
    ticks++;

    // Jalankan callback jika tersedia
    if (tick_callback != nullptr) {
        tick_callback();
    }
}

// Mengatur frekuensi PIT
void timer_init(unsigned hz) {
    // Frekuensi tidak valid
    if (hz == 0 || hz > PIT_FREQUENCY) {
        return;
    }

    // Hitung divisor PIT
    uint32_t divisor = PIT_FREQUENCY / hz;

    // Konfigurasi channel 0:
    // Channel 0, low/high byte, square wave
    outb(PIT_COMMAND, 0x36);

    // Kirim divisor byte rendah
    outb(PIT_CHANNEL0, divisor & 0xFF);

    // Kirim divisor byte tinggi
    outb(PIT_CHANNEL0, (divisor >> 8) & 0xFF);

    // Reset penghitung
    ticks = 0;

    // Daftarkan handler IRQ0
    irq_register(0, pit_handler);

}

// Mengambil jumlah tick
uint64_t timer_ticks() {
    return ticks;
}

// Mendaftarkan callback
void timer_on_tick(void (*callback)()) {
    tick_callback = callback;
}