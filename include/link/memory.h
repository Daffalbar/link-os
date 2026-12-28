#pragma once
#include <stddef.h>
#include <stdint.h>

void memory_init();
void* pmm_alloc_page();          // nullptr jika habis
void pmm_free_page(void* page);
void* pmm_alloc_pages(size_t count);  // page berurutan, untuk heap
void* kmalloc(size_t size);      // nullptr jika gagal
void kfree(void* ptr);

// tambahan modul C, dipakai untuk perintah `mem`
size_t pmm_total_pages();
size_t pmm_used_pages();
