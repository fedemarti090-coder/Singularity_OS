#include <stdint.h>
#include "serial.hpp"
#include "memory.hpp"
#include "gdt.hpp"
#include "idt.hpp"
#include "pic.hpp"
#include "timer.hpp"

extern "C" void kernel_main(uint32_t magic, uint32_t mb_addr) {
    (void)magic;
    (void)mb_addr;

    Serial::init();
    gdt::init();
    idt::init();
    pic::init();
    timer::init(1000);

    asm volatile ("sti");

    Serial::write_line("[PIT] Timer initialized at 1000 Hz");
    const uint64_t t0 = timer::ticks();
    timer::sleep_ms(500);
    const uint64_t t1 = timer::ticks();

    Serial::write("[PIT] Elapsed ticks after ~500ms: ");
    Serial::write_dec(static_cast<uint32_t>(t1 - t0));
    Serial::putc('\n');

    while (true) {
        asm volatile ("hlt");
    }
}