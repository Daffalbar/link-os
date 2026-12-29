#include <stdint.h>
#include <link/interrupts.h>

// Struktur GDT Entry
struct GdtEntry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_middle;
    uint8_t access;
    uint8_t granularity;
    uint8_t base_high;
} __attribute__((packed));

// Struktur GDT Pointer
struct GdtPointer {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

// GDT berisi 3 descriptor
static GdtEntry gdt[3];

// Pointer GDT
static GdtPointer gdt_pointer;

// Fungsi dari Assembly
extern "C" void gdt_load(const GdtPointer* ptr);

// Inisialisasi GDT
void gdt_init() {

    // Null Descriptor
    gdt[0] = {};

    // Kernel Code Segment
    gdt[1] = {
        0xFFFF,
        0x0000,
        0x00,
        0x9A,
        0xAF,
        0x00
    };

    // Kernel Data Segment
    gdt[2] = {
        0xFFFF,
        0x0000,
        0x00,
        0x92,
        0xCF,
        0x00
    };

    // Konfigurasi GDT Pointer
    gdt_pointer.limit = sizeof(gdt) - 1;
    gdt_pointer.base = (uint64_t)gdt;

    // Load GDT ke CPU
    gdt_load(&gdt_pointer);
}
