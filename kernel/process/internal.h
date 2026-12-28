// Hanya untuk modul D (scheduler dan semaphore).
#pragma once
#include <stdint.h>

struct Semaphore;

inline uint64_t irq_save() {
    uint64_t flags;
    asm volatile("pushfq; popq %0; cli" : "=r"(flags) : : "memory");
    return flags;
}

inline void irq_restore(uint64_t flags) {
    if (flags & (1u << 9))   // bit IF: nyalakan lagi hanya jika tadinya menyala
        asm volatile("sti" : : : "memory");
}

// Semua fungsi di bawah dipanggil dengan interrupt mati.
void sched_block_on(Semaphore* s);   // tidur sampai dibangunkan
bool sched_wake_one(Semaphore* s);   // bangunkan penunggu paling lama
