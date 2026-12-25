
#include <stdint.h>
#include <link/limine.h>
#include <link/shell.h>
#include <link/terminal.h>
#include <link/interrupts.h>
#include <link/panic.h>
#include <link/timer.h>

__attribute__((used, section(".limine_requests")))
static volatile uint64_t base_revision[] =
    LIMINE_BASE_REVISION(6);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0,
    .response = nullptr
};

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t requests_start[] =
    LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t requests_end[] =
    LIMINE_REQUESTS_END_MARKER;

[[noreturn]]
static void halt_cpu() {
    while (true) {
        asm volatile("cli; hlt");
    }
}

static void timer_test_callback() {
}

extern "C" uint64_t irq0_debug_count();

static uint64_t read_rflags() {
    uint64_t flags;

    asm volatile(
        "pushfq\n"
        "popq %0"
        : "=r"(flags)
    );

    return flags;
}

static void print_interrupt_status(const char* label) {
    uint64_t flags = read_rflags();

    term_write(label);

    if (flags & (1ULL << 9)) {
        term_write("ENABLED\n");
    } else {
        term_write("DISABLED\n");
    }
}

extern "C" [[noreturn]]
void kmain() {

    if (!LIMINE_BASE_REVISION_SUPPORTED(base_revision)) {
        halt_cpu();
    }

    auto* response = framebuffer_request.response;

    if (response == nullptr || response->framebuffer_count < 1) {
        halt_cpu();
    }

    auto* fb = response->framebuffers[0];

    if (fb->memory_model != LIMINE_FRAMEBUFFER_RGB ||
        fb->bpp != 32) {
        halt_cpu();
    }

    term_init(fb);

    term_write(
        "================================================\n"
        "                 LINK OS v0.1\n"
        "================================================\n\n"
        "Kernel initialized successfully.\n"
        "Architecture : x86_64\n"
        "Bootloader   : Limine\n\n"
    );

    term_write("Initializing GDT...\n");
    gdt_init();

    term_write("Initializing IDT...\n");
    idt_init();

    term_write("GDT and IDT initialized successfully.\n\n");

    timer_on_tick(timer_test_callback);

    term_write("Initializing PIT Timer...\n");
    timer_init(100);

    asm volatile("sti");

    print_interrupt_status("IF after STI: ");

    term_write("Checking terminal output...\n");

    print_interrupt_status("IF after term_write: ");

    term_write("Testing PIT Timer...\n");

    print_interrupt_status("IF before PIT wait: ");

    uint64_t timeout = 0;

    while (irq0_debug_count() < 100 &&
           timeout < 100000000) {
        asm volatile("pause");
        timeout++;
    }

    uint64_t irq_count = irq0_debug_count();

    if (irq_count >= 100) {
        term_write("PIT Timer: PASSED\n");
    } else {
        term_write("PIT Timer: FAILED\n");
    }

    print_interrupt_status("IF after PIT test: ");

    term_write("IRQ0 Counter: ");

    const char* digits = "0123456789";
    char buffer[21];
    int position = 20;
    buffer[position] = '\0';

    do {
        buffer[--position] = digits[irq_count % 10];
        irq_count /= 10;
    } while (irq_count > 0);

    term_write(&buffer[position]);
    term_write("\n");

    term_write("\nWelcome to LINK OS! Ketik 'help'.\n\n");

    shell_run();

    halt_cpu();
}
