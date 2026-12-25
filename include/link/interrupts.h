
#ifndef LINK_INTERRUPTS_H
#define LINK_INTERRUPTS_H

#include <stdint.h>

// Struktur register saat interrupt terjadi
struct InterruptFrame {
    uint64_t r15;
    uint64_t r14;
    uint64_t r13;
    uint64_t r12;
    uint64_t r11;
    uint64_t r10;
    uint64_t r9;
    uint64_t r8;
    uint64_t rbp;
    uint64_t rdi;
    uint64_t rsi;
    uint64_t rdx;
    uint64_t rcx;
    uint64_t rbx;
    uint64_t rax;
    uint64_t vector;
    uint64_t error_code;
};

// GDT dan IDT
void gdt_init();
void idt_init();

// Registrasi IRQ
void irq_register(int irq, void (*handler)());

// Dispatcher IRQ
extern "C" void irq_dispatch(InterruptFrame* frame);

// Exception handler
extern "C" [[noreturn]]
void exception_handler(InterruptFrame* frame);

uint8_t pic_read_master_mask();
uint8_t pic_read_master_irr();
uint8_t pic_read_master_isr();

#endif
