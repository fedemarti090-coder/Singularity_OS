#include <stdint.h>
#include "serial.hpp"
#include "memory.hpp"
#include "gdt.hpp"
#include "idt.hpp"

extern "C" void kernel_main(uint32_t magic, uint32_t mb_addr) {
    (void)magic;
    (void)mb_addr;

    Serial::init();
    gdt::init();
    idt::init();

    Serial::write_line("[IDT] IDT initialized (32 CPU exceptions registered)");

    while (true) {
        asm volatile ("hlt");
    }
}