BITS 32

MB_MAGIC     equ 0x1BADB002
MB_ALIGN     equ 1 << 0
MB_MEMINFO   equ 1 << 1
MB_VIDEO     equ 1 << 2
MB_FLAGS     equ MB_ALIGN | MB_MEMINFO | MB_VIDEO
MB_CHECKSUM  equ -(MB_MAGIC + MB_FLAGS)

section .multiboot
align 4
    dd MB_MAGIC
    dd MB_FLAGS
    dd MB_CHECKSUM
    ; header_addr, load_addr, load_end_addr, bss_end_addr, entry_addr (non usati senza flag bit 16)
    dd 0
    dd 0
    dd 0
    dd 0
    dd 0
    ; campi video (flag bit 2)
    dd 0        ; mode_type: 0 = linear graphics
    dd 1024     ; width
    dd 768      ; height
    dd 32       ; depth (bpp)

section .bss
align 16
stack_bottom:
    resb 16384
stack_top:

section .text
global _start
extern kernel_main

_start:
    cli
    mov esp, stack_top
    xor ebp, ebp

    push ebx
    push eax
    call kernel_main
    add esp, 8

.hang:
    cli
    hlt
    jmp .hang

section .note.GNU-stack noalloc noexec nowrite progbits