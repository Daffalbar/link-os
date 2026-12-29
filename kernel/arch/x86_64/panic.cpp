
#include <link/panic.h>
#include <link/terminal.h>

// Kernel Panic Handler
[[noreturn]]
void panic(const char* msg) {

    // Matikan interrupt agar tidak mengganggu proses panic
    asm volatile("cli");

    // Tampilkan pesan panic
    term_write("\n\n");
    term_write("========================================\n");
    term_write("           !!! KERNEL PANIC !!!\n");
    term_write("========================================\n");

    term_write("Reason: ");

    // Periksa apakah pesan tersedia
    if (msg != nullptr) {
        term_write(msg);
    } else {
        term_write("Unknown error");
    }

    term_write("\n\nSystem halted.\n");

    // Hentikan CPU
    while (true) {
        asm volatile("hlt");
    }
}
