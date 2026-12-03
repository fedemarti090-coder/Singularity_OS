ENTRY(_start)

SECTIONS
{
    . = 1M;
    __kernel_start = .;

    .text ALIGN(4K) :
    {
        *(.multiboot)
        *(.text*)
    }

    .rodata ALIGN(4K) :
    {
        *(.rodata*)
    }

    .data ALIGN(4K) :
    {
        *(.data*)
    }

    __bss_start = .;
    .bss ALIGN(4K) :
    {
        *(COMMON)
        *(.bss*)
    }
    __bss_end = .;

    . = ALIGN(4K);
    __kernel_end = .;
}