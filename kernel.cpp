#include <stdint.h>
#include "serial.hpp"
#include "memory.hpp"
#include "gdt.hpp"

extern "C" void kernel_main(uint32_t magic, uint32_t mb_addr) {
    (void)magic;
    (void)mb_addr;

    Serial::init();
    Serial::write_line("[GDT] Initializing Global Descriptor Table...");

    gdt::init();
    Serial::write_line("[GDT] GDT loaded OK");

    while (true) {
        asm volatile ("hlt");
    }
}