# Laporan Bagian C: Memori dan RAM Filesystem

## Tahap 1: Physical Memory Manager (selesai)
- `include/link/memory.h`: kontrak fungsi modul C, ditambah `pmm_total_pages()` dan `pmm_used_pages()` untuk perintah `mem`.
- `kernel/core/memory_requests.cpp`: request memory map dan HHDM ke Limine.
- `kernel/memory/page_allocator.cpp`: alokator halaman 4 KiB berbasis bitmap, maksimal 4 GiB.
- `kernel/core/kernel.cpp`: memanggil `memory_init()` dan tes sementara.

## Tahap 2: Heap (selesai)
- `kernel/memory/heap.cpp`: `kmalloc`/`kfree` dengan first-fit, belah dan gabung potongan. Ukuran heap tetap 1 MiB.
- `kernel/memory/page_allocator.cpp`: tambah `pmm_alloc_pages()` untuk page berurutan.
- Tes: harus muncul `[TES HEAP] OK`.

## Tahap 3: RAM filesystem (selesai)
- `include/link/ramfs.h`, `kernel/fs/ram_filesystem.cpp`: `fs_create`, `fs_write`, `fs_read`, `fs_remove`, `fs_list`.
- Tanpa folder, maksimal 32 file, nama maksimal 31 karakter. Isi hilang saat mesin mati.
- Tes: harus muncul `[TES FS] OK` (`fs_list` belum diuji).
- Perintah shell `ls`, `touch`, `write`, `cat`, `rm` menunggu bagian A.

## Cara tes
`make clean && make run`, harus muncul `[TES PMM] OK`.

## Catatan
- Belum ada lock, perlu dibahas dengan modul D sebelum scheduler aktif.
- Belum diuji di VirtualBox dan UEFI.
