
#include <stdint.h>
#include <link/interrupts.h>

#define KERNEL_CODE_SELECTOR 0x08

struct IdtEntry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t type_attr;
    uint16_t offset_middle;
    uint32_t offset_high;
    uint32_t reserved;
} __attribute__((packed));

struct IdtPointer {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

static IdtEntry idt[256];
static IdtPointer idt_pointer;

extern "C" void idt_load(const IdtPointer* ptr);
extern "C" void* isr_stub_table[32];
extern "C" void* irq_stub_table[16];

// PIC initialization
extern void pic_remap();

static void idt_set_gate(uint8_t vector, uint64_t handler) {
    idt[vector].offset_low = handler & 0xFFFF;
    idt[vector].selector = KERNEL_CODE_SELECTOR;
    idt[vector].ist = 0;
    idt[vector].type_attr = 0x8E;
    idt[vector].offset_middle = (handler >> 16) & 0xFFFF;
    idt[vector].offset_high = (handler >> 32) & 0xFFFFFFFF;
    idt[vector].reserved = 0;
}

void idt_init() {
    // Matikan interrupt selama proses inisialisasi
    asm volatile("cli");

    // Inisialisasi seluruh IDT
    for (int i = 0; i < 256; i++) {
        idt[i] = {};
    }

    // Daftarkan 32 CPU exception
    for (int i = 0; i < 32; i++) {
        idt_set_gate(i, (uint64_t)isr_stub_table[i]);
    }

    // Daftarkan 16 hardware IRQ
    for (int i = 0; i < 16; i++) {
        idt_set_gate(32 + i, (uint64_t)irq_stub_table[i]);
    }

    // Remapping PIC ketika interrupt masih nonaktif
    pic_remap();

    // Siapkan IDT Pointer
    idt_pointer.limit = sizeof(idt) - 1;
    idt_pointer.base = (uint64_t)idt;

    // Load IDT ke CPU
    idt_load(&idt_pointer);
}