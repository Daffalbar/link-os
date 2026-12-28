# Laporan Kode D: Proses, Scheduler, Semaphore

- **Penanggung jawab:** Christian Samuel Sagala
- **Tanggal:** 28 Desember 2026
- **Status:** versi dasar selesai, preemption belum aktif
- **Bantuan AI:** Claude

## Yang ditambahkan

| File | Isi |
|---|---|
| `kernel/process/process.cpp` | PCB, pembuatan dan penghentian thread, scheduler Round Robin, daftar proses |
| `kernel/process/switch.asm` | Context switch (NASM) |
| `kernel/process/internal.h` | Fungsi internal scheduler dan semaphore, pengaturan interrupt |
| `kernel/process/timer_stub.cpp` | Pengganti sementara `timer_on_tick` sampai Kode B siap |
| `kernel/sync/semaphore.cpp` | Semaphore dengan antrean FIFO |
| `kernel/sync/demo.cpp` | Demo tiga thread dan producer-consumer |
| `include/link/` | `process.h`, `semaphore.h`, `demo.h` |

## Yang diubah

- `Makefile`: menambah aturan NASM dan memasukkan `switch.o` saat linking.
- `kernel/core/kernel.cpp`: memanggil `proc_init()` sebelum shell dijalankan.

## Cara kerja

1. `proc_init()` mendaftarkan alur yang sedang berjalan sebagai proses `shell` (PID 0) dan membuat thread `idle`.
2. `proc_create()` mencari slot kosong, lalu menyiapkan stack awal thread baru.
3. Scheduler memilih thread berstatus ready secara bergiliran. `idle` hanya dipilih jika tidak ada thread lain yang bisa berjalan.
4. `context_switch()` menyimpan register dan stack pointer thread lama, lalu memulihkan milik thread baru.
5. `sem_wait()` menidurkan thread jika nilai semaphore 0. `sem_signal()` membangunkan penunggu paling lama.
6. Setelah timer Kode B siap, thread akan diganti otomatis setiap 5 tick.

## Fungsi

| Fungsi | Kegunaan |
|---|---|
| `proc_create` | Membuat kernel thread, mengembalikan PID atau -1 |
| `proc_exit` | Mengakhiri thread yang sedang berjalan |
| `proc_kill` | Menghentikan thread berdasarkan PID |
| `proc_yield` | Menyerahkan CPU secara sukarela |
| `proc_list` | Membaca daftar proses (usulan tambahan kontrak) |
| `sem_init`, `sem_wait`, `sem_signal` | Sinkronisasi antar-thread |

## Cara tes

Tambahkan sementara di `kernel/core/kernel.cpp`, setelah terminal siap dan sebelum shell, beserta `#include "link/demo.h"`:

```cpp
proc_init();   // jangan dipanggil dua kali
demo_producer_consumer_start();
demo_threads_start();
for (int i = 0; i < 500; i++) proc_yield();
```

Lalu jalankan:

```bash
make clean && make && make run
```

Hasil di QEMU: thread A, B, dan C masing-masing tampil 5 kali, dan producer-consumer selesai dengan `total (harus 210): 210`.

## Keterbatasan dan rencana

- Penjadwalan masih kooperatif sampai timer Kode B siap. Preemption belum diuji.
- `ps` dan `kill` belum bisa dicoba dari shell, menunggu perintahnya dari Kode A.
- `timer_stub.cpp` dihapus setelah `timer_on_tick` asli tersedia.
- Maksimal 16 slot proses (termasuk `shell` dan `idle`), stack statis 16 KiB tanpa guard page.
- Menghentikan thread yang sedang memegang semaphore bisa membuat thread lain menunggu terus.
- Demo producer-consumer tidak bisa diulang jika salah satu thread-nya dihentikan.
- Belum ada user mode dan system call.
- Belum diuji di VirtualBox.
- Tambahan kontrak `proc_init`, `proc_list`, dan `demo.h` menunggu persetujuan tim.
