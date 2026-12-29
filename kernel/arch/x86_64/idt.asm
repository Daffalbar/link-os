bits 64
default rel

section .text

global idt_load

; Memuat IDT ke CPU
idt_load:
    lidt [rdi]
    ret