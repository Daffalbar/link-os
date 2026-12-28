#include <stdint.h>
#include <link/limine.h>
#include <link/memory.h>
#include <link/ramfs.h>
#include <link/string.h>
#include <link/shell.h>
#include <link/terminal.h>
#include <link/process.h>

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

    term_init(fb);
    term_write("================================================\n"
               "                 LINK OS v0.1\n"
               "================================================\n\n"
               "Kernel initialized successfully.\n"
               "Architecture : x86_64\n"
               "Bootloader   : Limine\n\n"
               "Welcome to LINK OS! Ketik 'help'.\n\n");

    memory_init();

    // TES SEMENTARA modul C
    void* a = pmm_alloc_page();
    void* b = pmm_alloc_page();
    bool ok = a && b && a != b;
    if (ok) {
        *static_cast<volatile char*>(a) = 'x';  // halaman bisa ditulis
        pmm_free_page(a);
        ok = pmm_alloc_page() == a;             // halaman bekas dipakai lagi
        pmm_free_page(a);
        pmm_free_page(b);
        pmm_free_page(b);                       // double free harus diabaikan
        ok = ok && pmm_used_pages() == 0 && pmm_total_pages() > 0;
    }
    term_write(ok ? "[TES PMM] OK\n" : "[TES PMM] GAGAL\n");

    void* x = kmalloc(20);
    void* y = kmalloc(5000);  // lebih besar dari 1 page
    bool heap_ok = x && y && x != y;
    if (heap_ok) {
        kfree(x);
        heap_ok = kmalloc(20) == x;  // tempat bekas dipakai lagi
        kfree(x);
        kfree(x);                    // double free harus diabaikan
        kfree(y);
        void* z = kmalloc(8000);     // muat di awal jika potongan digabung
        heap_ok = heap_ok && z == x;
        kfree(z);
    }
    term_write(heap_ok ? "[TES HEAP] OK\n" : "[TES HEAP] GAGAL\n");

    char buf[16];
    bool fs_ok = fs_create("a.txt") == 0 && fs_create("a.txt") < 0 &&
                 fs_write("a.txt", "halo", 4) == 4 &&
                 fs_read("a.txt", buf, sizeof(buf)) == 4 &&
                 memcmp(buf, "halo", 4) == 0 &&
                 fs_remove("a.txt") == 0 &&
                 fs_read("a.txt", buf, sizeof(buf)) < 0;
    term_write(fs_ok ? "[TES FS] OK\n" : "[TES FS] GAGAL\n");

    proc_init();

    shell_run();
}