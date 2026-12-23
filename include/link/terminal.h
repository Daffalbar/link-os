#pragma once
#include <link/limine.h>

void term_init(limine_framebuffer* fb);
void term_putc(char c);
void term_write(const char* s);
void term_clear();
