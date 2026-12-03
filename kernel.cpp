#include <stdint.h>
#include "serial.hpp"
#include "memory.hpp"
#include "gdt.hpp"
#include "idt.hpp"
#include "pic.hpp"
#include "timer.hpp"
#include "rdtsc.hpp"
#include "pmm.hpp"
#include "paging.hpp"

extern "C" uint8_t __kernel_start;
extern "C" uint8_t __kernel_end;

extern "C" void kernel_main(uint32_t magic, uint32_t mb_addr)
{
    (void)magic;

    Serial::init();
    gdt::init();
    idt::init();
    pic::init();
    timer::init(1000);

    asm volatile("sti");

    const uint32_t k_start = reinterpret_cast<uint32_t>(&__kernel_start);
    const uint32_t k_end = reinterpret_cast<uint32_t>(&__kernel_end);

    pmm::init(mb_addr, k_start, k_end);
    paging::init(128u * 1024u * 1024u);

    Serial::write("[PAGING] Phys of 0x00100123: ");
    Serial::write_hex(paging::get_phys_addr(0x00100123u));
    Serial::putc('\n');

    while (true)
    {
        asm volatile("hlt");
    }
}