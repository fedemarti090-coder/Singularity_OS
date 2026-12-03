#include <stdint.h>

extern "C" void kernel_main(uint32_t magic, uint32_t mb_addr)
{
    (void)magic;
    (void)mb_addr;

    while (true)
    {
        asm volatile("hlt");
    }
}