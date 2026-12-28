#pragma once
#include <stddef.h>

// nilai negatif = gagal
int fs_create(const char* name);                              // 0 jika berhasil
int fs_write(const char* name, const void* data, size_t len); // jumlah byte
int fs_read(const char* name, void* buf, size_t max);         // jumlah byte
int fs_remove(const char* name);                              // 0 jika berhasil
void fs_list(void (*visit)(const char* name, size_t size));
