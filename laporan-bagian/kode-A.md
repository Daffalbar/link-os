# Laporan Kode A: Terminal, Keyboard, Shell

- **Penanggung jawab:** M. Daffa Aulia Albar
- **Tanggal:** 23 Desember 2026
- **Status:** versi dasar selesai
- **Bantuan AI:** Claude

## Yang ditambahkan

| File | Isi |
|---|---|
| `kernel/drivers/terminal.cpp` | Menggambar teks di framebuffer, cursor, newline, backspace, scroll, clear |
| `kernel/drivers/font8x8_basic.h` | Font bitmap 8x8 karya Daniel Hepper (public domain) |
| `kernel/drivers/keyboard.cpp` | Driver keyboard PS/2 dengan polling, layout US, mendukung Shift |
| `kernel/shell/shell.cpp` | Prompt, pembacaan baris, dan perintah |
| `kernel/lib/string.cpp` | `memcpy`, `memmove`, `memset`, `memcmp` |
| `include/link/` | `terminal.h`, `keyboard.h`, `shell.h`, `string.h` |

## Yang diubah

- `kernel/core/kernel.cpp`: setelah framebuffer siap, kernel menampilkan banner lalu menjalankan shell.
- `Makefile`: semua file `.cpp` di `kernel/` dikompilasi otomatis.

## Cara kerja

1. `kbd_getchar()` membaca status di port `0x64`, lalu scancode di port `0x60`, dan mengubahnya menjadi karakter.
2. `read_line()` menyusun karakter menjadi satu baris perintah.
3. `execute()` memisahkan nama perintah dan argumennya, lalu menjalankannya.
4. `term_putc()` menggambar tiap karakter piksel demi piksel. Font 8x8 ditampilkan 8x16.

## Perintah

| Perintah | Fungsi |
|---|---|
| `help` | Menampilkan daftar perintah |
| `clear` | Membersihkan layar |
| `echo <teks>` | Menampilkan teks |

## Cara tes

```bash
make clean && make run
```

Ketik `help`, `echo halo`, dan `clear`. Coba juga backspace, perintah yang tidak dikenal, dan isi layar sampai scroll. Semua sudah diuji di QEMU.

## Keterbatasan dan rencana

- Keyboard masih polling, nanti diganti IRQ1 setelah Kode B siap.
- `kbd_getchar()` perlu memanggil `proc_yield()` setelah scheduler dari Kode D siap.
- Tombol panah dan Caps Lock belum ditangani.
- Belum diuji di VirtualBox.
- Perintah `uptime`, `mem`, `ps`, `kill`, dan perintah file menunggu modul lain.