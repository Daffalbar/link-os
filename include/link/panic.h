
#ifndef LINK_PANIC_H
#define LINK_PANIC_H

// Menghentikan kernel dan menampilkan pesan error
[[noreturn]] void panic(const char* msg);

#endif
