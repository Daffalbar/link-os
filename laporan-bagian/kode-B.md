# Dokumentasi Module B --- LINK OS

## 1. Gambaran Umum

Dokumen ini menjelaskan pekerjaan Module B pada proyek LINK OS, yaitu
pengembangan fondasi arsitektur x86_64 untuk pengaturan descriptor
table, penanganan interrupt, timer, dan kernel panic.

Module B dikerjakan pada folder `kernel/arch/x86_64/`, dengan header
antarmuka di `include/link/`.

Ruang lingkup pekerjaan mengikuti pembagian tugas pada PRD LINK OS:

-   Global Descriptor Table (GDT)
-   Interrupt Descriptor Table (IDT)
-   Penanganan CPU exception dan hardware interrupt
-   PIC (Programmable Interrupt Controller)
-   PIT (Programmable Interval Timer)
-   Kernel panic

Implementasi ini ditujukan untuk kernel x86_64 berbasis C++20
freestanding dan NASM, yang dijalankan melalui Limine dan diuji
menggunakan QEMU.

## 2. Struktur File

File utama yang dikerjakan untuk Module B:

``` text
include/link/
├── interrupts.h
├── panic.h
└── timer.h

kernel/arch/x86_64/
├── gdt.cpp
├── gdt.asm
├── idt.cpp
├── idt.asm
├── interrupts.cpp
├── interrupts.asm
├── panic.cpp
├── pic.cpp
└── timer.cpp
```

Selain file tersebut, integrasi build dan pemanggilan inisialisasi juga
melibatkan `Makefile` dan `kernel/core/kernel.cpp`. Keduanya merupakan
file bersama sehingga perubahan perlu melalui proses review tim.

## 3. Global Descriptor Table (GDT)

GDT digunakan untuk menyediakan descriptor segmen yang dibutuhkan CPU.
Implementasi Module B menyiapkan tiga entri:

1.  Null descriptor.
2.  Kernel code segment.
3.  Kernel data segment.

File `gdt.cpp` menyiapkan struktur descriptor dan pointer GDT, kemudian
memanggil fungsi assembly `gdt_load()`.

File `gdt.asm` menjalankan instruksi `lgdt` untuk memuat GDT. Setelah
itu, kode melakukan far return untuk memuat ulang code segment register
(`CS`), lalu mengatur data segment register (`DS`, `ES`, dan `SS`).

Tujuan tahap ini adalah memastikan CPU menggunakan descriptor kernel
yang disiapkan oleh kernel.

## 4. Interrupt Descriptor Table (IDT)

IDT berisi alamat handler yang akan dipanggil CPU ketika terjadi
exception atau interrupt.

Implementasi `idt.cpp` melakukan beberapa langkah:

1.  Menonaktifkan interrupt sementara menggunakan `cli`.
2.  Mengosongkan seluruh 256 entri IDT.
3.  Memasang 32 entry pertama untuk CPU exception.
4.  Memasang 16 entry berikutnya untuk IRQ dari PIC.
5.  Memanggil `pic_remap()` untuk memindahkan rentang vector IRQ PIC
    agar tidak bertabrakan dengan vector CPU exception.
6.  Membuat IDT pointer dan memuatnya menggunakan `idt_load()`.

File `idt.asm` menjalankan instruksi `lidt` untuk memuat IDT ke CPU.

## 5. CPU Exception dan Kernel Panic

CPU exception adalah kondisi khusus yang dilaporkan CPU, misalnya
invalid opcode atau division by zero.

File `interrupts.asm` menyediakan stub untuk CPU exception. Stub
menyiapkan nomor vector dan error code (jika exception tersebut
menyediakannya), menyimpan register, lalu meneruskan kontrol ke
`exception_handler()`.

File `interrupts.cpp` memeriksa vector exception dan meneruskan pesan
yang sesuai ke fungsi `panic()`.

Kernel panic digunakan ketika kernel mengalami kondisi yang tidak dapat
dilanjutkan. Implementasi panic menampilkan pesan kesalahan dan
menghentikan eksekusi kernel agar kondisi kegagalan tidak berlanjut
secara tidak terkendali.

### Pengujian exception

Exception invalid opcode diuji menggunakan instruksi `ud2`.

Hasil pengujian sebelumnya menunjukkan bahwa CPU masuk ke handler
exception dan menampilkan Kernel Panic dengan pesan Invalid Opcode.
Setelah pengujian, instruksi `ud2` dihapus dari alur boot normal.

## 6. PIC dan IRQ Dispatcher

PIC 8259 mengelola interrupt hardware legacy. Implementasi `pic.cpp`
melakukan remapping PIC:

-   Master PIC menggunakan vector base `0x20`.
-   Slave PIC menggunakan vector base `0x28`.

PIC awalnya di-mask saat proses inisialisasi. Fungsi `pic_unmask_irq()`
membuka mask IRQ yang akan digunakan. Untuk IRQ dari slave PIC, cascade
IRQ2 pada master PIC juga dibuka.

Setelah handler IRQ dipanggil, `pic_send_eoi()` mengirim End Of
Interrupt (EOI) kepada PIC agar interrupt berikutnya dapat diproses.

File `interrupts.asm` menyediakan 16 IRQ stub. Setiap stub menyimpan
register dan meneruskan frame interrupt ke `irq_dispatch()`.

Fungsi `irq_register()` pada `interrupts.cpp` digunakan untuk
mendaftarkan handler untuk nomor IRQ tertentu. Ketika IRQ diterima,
`irq_dispatch()`:

1.  Memvalidasi interrupt frame.
2.  Mengubah vector IDT menjadi nomor IRQ.
3.  Memperbarui penghitung debug IRQ0 jika interrupt berasal dari IRQ0.
4.  Memanggil handler yang telah didaftarkan, jika tersedia.
5.  Mengirim EOI ke PIC.

## 7. PIT Timer

PIT (Programmable Interval Timer) digunakan sebagai sumber interrupt
periodik untuk kebutuhan timer kernel.

Implementasi `timer.cpp` mengatur channel 0 PIT melalui port I/O:

-   Command port: `0x43`
-   Channel 0 data port: `0x40`
-   Frekuensi dasar PIT: `1193182 Hz`

Fungsi `timer_init(hz)` menghitung divisor berdasarkan frekuensi yang
diminta, mengatur PIT channel 0, mengatur ulang penghitung tick, lalu
mendaftarkan `pit_handler()` pada IRQ0.

Setiap kali `pit_handler()` dijalankan, nilai tick bertambah dan
callback yang didaftarkan melalui `timer_on_tick()` dipanggil jika
tersedia.

Antarmuka timer yang disediakan:

``` cpp
void timer_init(unsigned hz);
uint64_t timer_ticks();
void timer_on_tick(void (*callback)());
```

## 8. Integrasi dan Urutan Inisialisasi

Pada alur inisialisasi kernel, komponen Module B dipanggil dengan urutan
umum berikut:

1.  Inisialisasi GDT melalui `gdt_init()`.
2.  Inisialisasi IDT dan remapping PIC melalui `idt_init()`.
3.  Pendaftaran callback timer melalui `timer_on_tick()`.
4.  Inisialisasi PIT dan pendaftaran handler IRQ0 melalui
    `timer_init(100)`.
5.  Mengaktifkan interrupt CPU menggunakan instruksi `sti`.

Urutan ini penting agar descriptor table dan handler sudah disiapkan
sebelum interrupt hardware diaktifkan.

## 9. Pengujian yang Telah Dilakukan

Pengujian dilakukan dengan membangun kernel dan menjalankannya di QEMU.

  -----------------------------------------------------------------------
  Pengujian                           Hasil terakhir
  ----------------------------------- -----------------------------------
  Kompilasi C++ kernel                Berhasil

  Kompilasi assembly NASM             Berhasil

  Linking kernel ELF                  Berhasil

  Pembuatan ISO bootable              Berhasil

  Boot kernel melalui QEMU            Berhasil

  Inisialisasi GDT dan IDT            Berhasil

  Pengujian CPU exception dengan      Berhasil masuk ke Kernel Panic
  `ud2`                               

  Status Interrupt Flag setelah `sti` ENABLED

  Output terminal setelah interrupt   Normal
  diaktifkan                          

  Penerimaan PIT IRQ0 oleh dispatcher Belum berhasil
  -----------------------------------------------------------------------

### Hasil pengujian PIT terakhir

Output QEMU terakhir menunjukkan:

``` text
Initializing PIT Timer...
IF after STI: ENABLED
Checking terminal output...
IF after term_write: ENABLED
Testing PIT Timer...
IF before PIT wait: ENABLED
PIT Timer: FAILED
IF after PIT test: ENABLED
IRQ0 Counter: 0
```

Hasil tersebut menunjukkan bahwa interrupt flag CPU aktif, tetapi
penghitung IRQ0 tidak bertambah selama pengujian. Dengan demikian, PIT
IRQ0 belum terbukti mencapai `irq_dispatch()`.

Pemeriksaan PIC sebelumnya juga menunjukkan IRQ0 dalam kondisi unmasked
dan pending, sedangkan ISR master PIC belum menunjukkan IRQ0 sedang
dilayani. Pemeriksaan QEMU sebelumnya memperlihatkan konfigurasi Local
APIC dan IOAPIC, tetapi informasi tersebut masih merupakan bahan
diagnosis, bukan implementasi driver APIC/IOAPIC.

## 10. Kendala yang Masih Terbuka

Kendala utama Module B saat dokumentasi ini dibuat adalah jalur
pengiriman interrupt PIT IRQ0 sampai ke CPU dan IRQ dispatcher.

Hal yang sudah diketahui:

-   CPU Interrupt Flag sudah ENABLED setelah `sti`.
-   IRQ0 pada master PIC sudah unmasked.
-   PIC pernah melaporkan IRQ0 pending.
-   `irq0_debug_counter` tetap bernilai 0.
-   Kernel tetap dapat melanjutkan boot dan menampilkan shell.

Karena itu, keberhasilan kompilasi dan boot belum dapat dianggap sebagai
bukti bahwa PIT Timer sudah berfungsi. Pemeriksaan lanjutan perlu
difokuskan pada konfigurasi dan jalur interrupt hardware, tanpa
mengklaim timer telah selesai.

## 11. Status Pekerjaan

  -----------------------------------------------------------------------
  Komponen                            Status
  ----------------------------------- -----------------------------------
  GDT                                 Implementasi dan inisialisasi
                                      berhasil diuji

  IDT                                 Implementasi dan inisialisasi
                                      berhasil diuji

  CPU exception handler               Berhasil diuji

  Kernel panic                        Berhasil diuji melalui exception

  PIC remapping dan pengaturan mask   Sudah diimplementasikan

  IRQ stub dan dispatcher             Sudah diimplementasikan; jalur
                                      hardware IRQ0 belum berhasil
                                      dibuktikan

  PIT Timer                           Sudah diimplementasikan; IRQ0 belum
                                      mencapai dispatcher

  Build dan boot QEMU                 Berhasil
  -----------------------------------------------------------------------

## 12. Catatan Integrasi Tim

Kontrak antarmuka Module B mengikuti PRD:

``` cpp
void gdt_init();
void idt_init();
void irq_register(int irq, void (*handler)());
void timer_init(unsigned hz);
uint64_t timer_ticks();
void timer_on_tick(void (*callback)());
[[noreturn]] void panic(const char* msg);
```

Perubahan pada file bersama seperti `Makefile` dan
`kernel/core/kernel.cpp` perlu ditinjau anggota tim lain melalui Pull
Request. Pull Request Module B sebaiknya belum di-merge sebelum kendala
PIT IRQ0 ditinjau dan status pengujiannya diperbarui.

------------------------------------------------------------------------

**Kesimpulan:** Module B telah memiliki implementasi dasar GDT, IDT, CPU
exception, kernel panic, PIC, IRQ stub/dispatcher, dan PIT. Kernel
berhasil di-build dan boot di QEMU. Namun, PIT IRQ0 masih belum mencapai
IRQ dispatcher sehingga fungsi timer periodik belum dapat dinyatakan
berhasil.
