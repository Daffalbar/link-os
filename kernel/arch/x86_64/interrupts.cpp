
#include <stdint.h>
#include <link/interrupts.h>
#include <link/panic.h>

// Daftar nama CPU exception
static const char* exception_messages[32] = {
    "Division By Zero",
    "Debug",
    "Non-Maskable Interrupt",
    "Breakpoint",
    "Overflow",
    "Bound Range Exceeded",
    "Invalid Opcode",
    "Device Not Available",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Invalid TSS",
    "Segment Not Present",
    "Stack-Segment Fault",
    "General Protection Fault",
    "Page Fault",
    "Reserved",
    "x87 Floating Point Exception",
    "Alignment Check",
    "Machine Check",
    "SIMD Floating Point Exception",
    "Virtualization Exception",
    "Control Protection Exception",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Hypervisor Injection Exception",
    "VMM Communication Exception",
    "Security Exception",
    "Reserved"
};

// Handler exception
extern "C"
[[noreturn]]
void exception_handler(InterruptFrame* frame) {

    if (frame == nullptr) {
        panic("Unknown CPU Exception");
    }

    if (frame->vector < 32) {
        panic(exception_messages[frame->vector]);
    }

    panic("Unknown CPU Exception");
}


#include <stdint.h>
#include <link/interrupts.h>
#include <link/panic.h>

// Fungsi dari PIC
extern void pic_unmask_irq(uint8_t irq);
extern void pic_send_eoi(uint8_t irq);

extern uint8_t pic_read_master_mask();
extern uint8_t pic_read_master_irr();

// Array handler untuk 16 IRQ
static void (*irq_handlers[16])() = {};

// Mendaftarkan handler IRQ
void irq_register(int irq, void (*handler)()) {
    if (irq < 0 || irq >= 16) {
        return;
    }

    irq_handlers[irq] = handler;

    // Aktifkan IRQ yang didaftarkan
    pic_unmask_irq((uint8_t)irq);
}

static volatile uint64_t irq0_debug_counter = 0;

extern "C" uint64_t irq0_debug_count() {
    return irq0_debug_counter;
}

// Dispatcher hardware interrupt
extern "C"
void irq_dispatch(InterruptFrame* frame) {
    if (frame == nullptr) {
        return;
    }

    int irq = (int)frame->vector - 32;

    if (irq < 0 || irq >= 16) {
        return;
    }

    if (irq == 0) {
        irq0_debug_counter++;
    }

    // EOI dikirim dulu: handler timer bisa pindah proses dan tidak langsung kembali.
    pic_send_eoi((uint8_t)irq);

    if (irq_handlers[irq] != nullptr) {
        irq_handlers[irq]();
    }

}