; void context_switch(uint64_t* old_rsp, uint64_t new_rsp)
; rdi = tempat menyimpan RSP lama, rsi = RSP baru
bits 64
section .text
global context_switch

context_switch:
    push rbp            ; register callee-saved (System V ABI)
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov [rdi], rsp      ; simpan stack thread lama
    mov rsp, rsi        ; pindah ke stack thread baru
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop rbp
    ret                 ; lanjut di titik thread baru terakhir berhenti

section .note.GNU-stack noalloc noexec nowrite progbits
