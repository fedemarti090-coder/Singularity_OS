#include <stdint.h>
#include "serial.hpp"

extern "C" void kernel_main(uint32_t magic, uint32_t mb_addr) {
    Serial::init();
    Serial::write_line("[COM1] Serial initialized at 115200 8N1");
    Serial::write("[COM1] Magic: ");
    Serial::write_hex(magic);
    Serial::write(" | MB info: ");
    Serial::write_hex(mb_addr);
    Serial::putc('\n');

    while (true) {
        asm volatile ("hlt");
    }
}