
#include <stdint.h>
#include <link/limine.h>

// Limine protocol revision
__attribute__((used, section(".limine_requests")))
static volatile uint64_t base_revision[] = LIMINE_BASE_REVISION(6);

// Request framebuffer
__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0,
    .response = nullptr
};

// Limine request markers
__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t requests_start[] =
    LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t requests_end[] =
    LIMINE_REQUESTS_END_MARKER;

// Stop CPU
[[noreturn]]
static void halt_cpu() {
    while (true) {
        asm volatile("cli; hlt");
    }
}

// Kernel entry point
extern "C" [[noreturn]]
void kmain() {

    // Check Limine protocol compatibility
    if (!LIMINE_BASE_REVISION_SUPPORTED(base_revision)) {
        halt_cpu();
    }

    // Check framebuffer response
    auto* response = framebuffer_request.response;

    if (response == nullptr || response->framebuffer_count < 1) {
        halt_cpu();
    }

    auto* fb = response->framebuffers[0];

    if (fb->memory_model != LIMINE_FRAMEBUFFER_RGB ||
        fb->bpp != 32) {
        halt_cpu();
    }

    // Paint the screen dark blue
    volatile uint32_t* pixels =
        static_cast<volatile uint32_t*>(fb->address);

    uint32_t color = 0x00102040;

    for (uint64_t y = 0; y < fb->height; y++) {
        for (uint64_t x = 0; x < fb->width; x++) {
            pixels[y * (fb->pitch / 4) + x] = color;
        }
    }

    // Kernel successfully initialized
    halt_cpu();
}
