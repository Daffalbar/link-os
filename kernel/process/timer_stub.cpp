// SEMENTARA: supaya build sukses sebelum modul B selesai (tanpa preemption).
// Simbol weak otomatis kalah oleh timer_on_tick asli. Hapus setelah itu.
__attribute__((weak)) void timer_on_tick(void (*)()) {}
