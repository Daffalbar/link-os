
bits 64
default rel

section .text

extern exception_handler
extern irq_dispatch

global isr_stub_table
global irq_stub_table

; =================================
; CPU EXCEPTION
; =================================

%macro ISR_NO_ERROR 1
isr_stub_%1:
    push qword 0
    push qword %1
    jmp isr_common
%endmacro

%macro ISR_ERROR 1
isr_stub_%1:
    push qword %1
    jmp isr_common
%endmacro

ISR_NO_ERROR 0
ISR_NO_ERROR 1
ISR_NO_ERROR 2
ISR_NO_ERROR 3
ISR_NO_ERROR 4
ISR_NO_ERROR 5
ISR_NO_ERROR 6
ISR_NO_ERROR 7
ISR_ERROR    8
ISR_NO_ERROR 9
ISR_ERROR   10
ISR_ERROR   11
ISR_ERROR   12
ISR_ERROR   13
ISR_ERROR   14
ISR_NO_ERROR 15
ISR_NO_ERROR 16
ISR_ERROR   17
ISR_NO_ERROR 18
ISR_NO_ERROR 19
ISR_NO_ERROR 20
ISR_ERROR   21
ISR_NO_ERROR 22
ISR_NO_ERROR 23
ISR_NO_ERROR 24
ISR_NO_ERROR 25
ISR_NO_ERROR 26
ISR_NO_ERROR 27
ISR_NO_ERROR 28
ISR_ERROR   29
ISR_ERROR   30
ISR_NO_ERROR 31

; Simpan register
%macro SAVE_REGISTERS 0
    cld
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
%endmacro

; CPU exception dispatcher
isr_common:
    SAVE_REGISTERS

    mov rdi, rsp
    and rsp, -16

    call exception_handler

    ud2

; =================================
; HARDWARE IRQ
; =================================

%macro IRQ_STUB 1
irq_stub_%1:
    push qword 0
    push qword (32 + %1)
    jmp irq_common
%endmacro

%assign i 0
%rep 16
    IRQ_STUB i
%assign i i+1
%endrep

; IRQ dispatcher
irq_common:
    SAVE_REGISTERS

    ; Simpan posisi stack
    mov r12, rsp

    ; Argumen InterruptFrame
    mov rdi, rsp

    ; Alignment stack
    and rsp, -16

    call irq_dispatch

    ; Pulihkan stack
    mov rsp, r12

    ; Pulihkan register
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax

    ; Hapus vector dan error code
    add rsp, 16

    ; Kembali dari interrupt
    iretq

; =================================
; STUB TABLES
; =================================

section .rodata

align 8

isr_stub_table:
%assign i 0
%rep 32
    dq isr_stub_%+i
%assign i i+1
%endrep

align 8

irq_stub_table:
%assign i 0
%rep 16
    dq irq_stub_%+i
%assign i i+1
%endrep
