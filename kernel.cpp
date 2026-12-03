#include <stdint.h>
#include "serial.hpp"
#include "memory.hpp"
#include "gdt.hpp"
#include "idt.hpp"
#include "pic.hpp"

extern "C" void kernel_main(uint32_t magic, uint32_t mb_addr) {
    (void)magic;
    (void)mb_addr;

    Serial::init();
    gdt::init();
    idt::init();
    pic::init();

    Serial::write_line("[PIC] Remapped IRQ 0..15 to IDT 32..47 (all masked)");

    while (true) {
        asm volatile ("hlt");
    }
}