
#include <stdint.h>

// Mengirim data ke I/O port
static inline void outb(uint16_t port, uint8_t value) {
    asm volatile(
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}

// Membaca data dari I/O port
static inline uint8_t inb(uint16_t port) {
    uint8_t value;

    asm volatile(
        "inb %1, %0"
        : "=a"(value)
        : "Nd"(port)
    );

    return value;
}

// Memberikan jeda I/O
static inline void io_wait() {
    outb(0x80, 0);
}

// Inisialisasi dan remapping PIC
void lapic_enable_pic();

void pic_remap() {
    lapic_enable_pic();  // buka jalur interrupt PIC di Local APIC

    // ICW1: mulai proses inisialisasi
    outb(0x20, 0x11);
    io_wait();

    outb(0xA0, 0x11);
    io_wait();

    // ICW2: offset interrupt
    outb(0x21, 0x20);
    io_wait();

    outb(0xA1, 0x28);
    io_wait();

    // ICW3: hubungan master dan slave
    outb(0x21, 0x04);
    io_wait();

    outb(0xA1, 0x02);
    io_wait();

    // ICW4: mode 8086
    outb(0x21, 0x01);
    io_wait();

    outb(0xA1, 0x01);
    io_wait();

    // Mask seluruh IRQ terlebih dahulu
    outb(0x21, 0xFF);
    outb(0xA1, 0xFF);
}

// Membuka mask IRQ tertentu
void pic_unmask_irq(uint8_t irq) {
    uint16_t port;

    if (irq < 8) {
        port = 0x21;
    } else {
        port = 0xA1;
        irq -= 8;
    }

    uint8_t mask = inb(port);
    mask &= ~(1 << irq);

    outb(port, mask);

    // Jika menggunakan slave PIC, buka IRQ2 pada master
    if (port == 0xA1) {
        mask = inb(0x21);
        mask &= ~(1 << 2);
        outb(0x21, mask);
    }
}

// Mengirim End Of Interrupt
void pic_send_eoi(uint8_t irq) {
    if (irq >= 8) {
        outb(0xA0, 0x20);
    }

    outb(0x20, 0x20);
}

// Membaca interrupt mask dari master PIC
uint8_t pic_read_master_mask() {
    return inb(0x21);
}

// Membaca Interrupt Request Register master PIC
uint8_t pic_read_master_irr() {
    outb(0x20, 0x0A);
    return inb(0x20);
}

// Membaca In-Service Register master PIC
uint8_t pic_read_master_isr() {
    outb(0x20, 0x0B);
    return inb(0x20);
}