#include <stdint.h>
#include "serial.hpp"
#include "memory.hpp"
#include "gdt.hpp"
#include "idt.hpp"
#include "pic.hpp"
#include "timer.hpp"
#include "rdtsc.hpp"

namespace
{

    alignas(64) uint8_t g_bench_src[65536];
    alignas(64) uint8_t g_bench_dst[65536];

} // namespace

extern "C" void kernel_main(uint32_t magic, uint32_t mb_addr)
{
    (void)magic;
    (void)mb_addr;

    Serial::init();
    gdt::init();
    idt::init();
    pic::init();
    timer::init(1000);

    asm volatile("sti");

    const uint64_t c0 = cpu::rdtsc_serialized();
    memset(g_bench_src, 0x5A, sizeof(g_bench_src));
    const uint64_t c1 = cpu::rdtsc_serialized();

    const uint64_t c2 = cpu::rdtsc_serialized();
    memcpy(g_bench_dst, g_bench_src, sizeof(g_bench_src));
    const uint64_t c3 = cpu::rdtsc_serialized();

    Serial::write("[RDTSC] memset 64KB cycles: ");
    Serial::write_dec(cpu::delta_cycles32(c0, c1));
    Serial::write(" | memcpy 64KB cycles: ");
    Serial::write_dec(cpu::delta_cycles32(c2, c3));
    Serial::putc('\n');

    while (true)
    {
        asm volatile("hlt");
    }
}