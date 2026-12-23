PRD LINK OS v1.0
1. Tujuan dan batasan
LINK OS adalah kernel edukasi x86_64 yang benar-benar boot lewat Limine 12.12.0, ditulis dengan C++20 freestanding dan Assembly (NASM). Dikerjakan 4 orang untuk tugas mata kuliah Sistem Operasi, dengan tenggat 1 bulan.
Repo: https://github.com/Daffalbar/link-os
Kondisi awal: kernel boot di QEMU. Terminal teks, keyboard PS/2 (polling), shell (help, clear, echo), Makefile multi-file untuk C++, dan kernel/lib/ (memcpy, memmove, memset, memcmp) sudah ada. Belum ada aturan NASM di Makefile, stub modul B-D, interrupt, maupun manajemen memori. Boot di VirtualBox dan UEFI belum diuji.
2. Scope
Prioritas	Fitur	Selesai jika
Wajib	Terminal teks	teks, newline, backspace, dan scroll tampil benar
Wajib	Keyboard dan shell	bisa mengetik dan menjalankan help, clear, echo
Wajib	GDT, IDT, timer	exception menampilkan pesan panic; uptime bertambah
Wajib	Memori	mem menampilkan pemakaian; alokasi dan bebas berulang tidak crash
Wajib	Proses dan Round Robin	minimal 3 kernel thread berjalan bergantian; ada ps dan kill
Wajib	Semaphore	demo producer-consumer berjalan tanpa data hilang atau macet
Wajib	RAM filesystem	ls, touch, write, cat, rm berfungsi
Opsional	System call dan user mode	hanya jika semua yang wajib stabil
Di luar scope: disk sungguhan, jaringan, GUI, multi-core, dan USB.
3. Pembagian tugas
Orang	Modul	Folder
A	Terminal, keyboard, shell	kernel/drivers/, kernel/shell/
B	GDT, IDT, interrupt, timer, panic	kernel/arch/x86_64/
C	Physical allocator, heap, RAM filesystem	kernel/memory/, kernel/fs/
D	PCB, scheduler, context switch, semaphore	kernel/process/, kernel/sync/
File bersama (Makefile, boot/, kernel/core/, kernel/lib/, include/) hanya diubah lewat pull request yang dilihat minimal satu anggota lain.
4. Kontrak antar-modul
Semua header ada di include/link/. Nama dan bentuk fungsi di bawah tidak boleh diubah sepihak. Fungsi yang belum jadi dibuat sebagai stub agar modul lain tetap bisa di-build.
// A: terminal.h, keyboard.h
void term_init(limine_framebuffer* fb);
void term_putc(char c);
void term_write(const char* s);
void term_clear();
char kbd_getchar();              // menunggu sampai ada input

// B: interrupts.h, timer.h, panic.h
void gdt_init();
void idt_init();
void irq_register(int irq, void (*handler)());
void timer_init(unsigned hz);
uint64_t timer_ticks();
void timer_on_tick(void (*callback)());
[[noreturn]] void panic(const char* msg);

// C: memory.h, ramfs.h
void memory_init();
void* pmm_alloc_page();          // nullptr jika habis
void pmm_free_page(void* page);
void* kmalloc(size_t size);      // nullptr jika gagal
void kfree(void* ptr);
int fs_create(const char* name);
int fs_write(const char* name, const void* data, size_t len);
int fs_read(const char* name, void* buf, size_t max);
int fs_remove(const char* name);
void fs_list(void (*visit)(const char* name, size_t size));

// D: process.h, semaphore.h
int proc_create(const char* name, void (*entry)());  // PID, -1 jika gagal
void proc_exit();
int proc_kill(int pid);
void proc_yield();
struct Semaphore;
void sem_init(Semaphore* s, int value);
void sem_wait(Semaphore* s);
void sem_signal(Semaphore* s);
Fungsi fs_* mengembalikan nilai negatif jika gagal. pmm_alloc_page mengembalikan alamat virtual yang bisa langsung dipakai.
5. Milestone
Minggu	Target gabungan
1	Makefile multi-file (C++ dan NASM), header kontrak beserta stub, terminal teks, GDT dan IDT
2	Timer, keyboard, shell dasar, page allocator dan heap
3	Context switch, Round Robin, semaphore, RAM filesystem
4	Integrasi, uji VirtualBox, dokumentasi, latihan demo. Tidak ada fitur baru
Keyboard saat ini memakai polling PS/2; ganti ke IRQ1 setelah modul B siap. Setelah scheduler ada, kbd_getchar() memanggil proc_yield() saat menunggu.

Perintah shell baru (uptime, mem, ps, kill, ls, dan lainnya) ditambahkan oleh anggota A di kernel/shell/; anggota B, C, dan D cukup menyediakan fungsinya.
6. Aturan kerja
• Satu fitur satu branch, misalnya feat/terminal.
• Merge ke main hanya jika make clean && make berhasil dan sudah diuji di QEMU.
• Integrasi ke main minimal sekali seminggu.
• Setiap pull request menjelaskan apa yang berubah dan cara mengujinya.
7. Instruksi untuk AI
Setiap anggota memberikan seluruh dokumen ini ke AI masing-masing, beserta isi file yang akan diubah, lalu menambahkan: “Saya anggota [A/B/C/D], kerjakan hanya modul saya.”
• Jangan mengganti nama proyek, arsitektur, bootloader, atau struktur folder.
• Kernel bersifat freestanding: tidak ada libstdc++, exception, RTTI, atau libc. new dan delete tidak tersedia.
• memcpy, memmove, memset, dan memcmp disediakan di kernel/lib/, karena compiler bisa memanggilnya sendiri.
• SSE dan floating point dimatikan.
• Request Limine diletakkan di kernel/core/. Gunakan memory map dan HHDM dari Limine untuk memori.
• Ikuti kontrak di bagian 4. Jika kontrak perlu diubah, usulkan dulu ke tim.
• Kerjakan bertahap, jelaskan kodenya, dan sertakan cara mengujinya.
• Jangan menyatakan fitur berhasil sebelum dijalankan di QEMU.