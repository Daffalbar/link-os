#pragma once
#include <stddef.h>
#include <stdint.h>

// Kontrak PRD bagian 4
int  proc_create(const char* name, void (*entry)());  // PID, -1 jika gagal
void proc_exit();
int  proc_kill(int pid);                              // 0 sukses, -1 gagal
void proc_yield();

// Tambahan (perlu disepakati tim)
void proc_init();   // dipanggil sekali dari kernel/core
void proc_list(void (*visit)(int pid, const char* name, const char* state));
