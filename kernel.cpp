#include <stdint.h>
#include "serial.hpp"
#include "memory.hpp"

extern "C" void kernel_main(uint32_t magic, uint32_t mb_addr)
{
    (void)magic;
    (void)mb_addr;

    Serial::init();
    Serial::write_line("[MEM] Testing memory primitives...");

    char buf1[32];
    char buf2[32];

    memset(buf1, 'A', sizeof(buf1));
    buf1[31] = '\0';
    memcpy(buf2, buf1, sizeof(buf1));

    bool ok_copy = (memcmp(buf1, buf2, sizeof(buf1)) == 0) &&
                   (mem::strlen(buf2) == 31) &&
                   (mem::strcmp(buf1, buf2) == 0);

    char ov[16] = "123456789";
    memmove(ov + 2, ov, 7);
    ov[9] = '\0';
    bool ok_move = (mem::strcmp(ov, "121234567") == 0);

    if (ok_copy && ok_move)
    {
        Serial::write_line("[MEM] Base memory primitives OK");
    }
    else
    {
        Serial::write_line("[MEM] Base memory primitives FAILED");
    }

    while (true)
    {
        asm volatile("hlt");
    }
}