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
#include "heap.hpp"

extern "C" uint8_t __kernel_start;
extern "C" uint8_t __kernel_end;

namespace
{

    alignas(4096) uint8_t g_heap_pool[4u * 1024u * 1024u];

} // namespace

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
    heap::init(reinterpret_cast<uint32_t>(&g_heap_pool[0]), sizeof(g_heap_pool));

    const size_t free_before = heap::free_bytes();
    auto *arr = new uint8_t[4096];
    auto *obj = new uint32_t[128];

    if (arr && obj)
    {
        arr[0] = 0xAA;
        arr[4095] = 0x55;
        obj[0] = 0x12345678u;
    }

    Serial::write("[HEAP] ptrs: ");
    Serial::write_hex(reinterpret_cast<uint32_t>(arr));
    Serial::write(" , ");
    Serial::write_hex(reinterpret_cast<uint32_t>(obj));
    Serial::write(" | Used after alloc: ");
    Serial::write_dec(static_cast<uint32_t>(heap::used_bytes()));
    Serial::putc('\n');

    delete[] arr;
    delete[] obj;

    Serial::write("[HEAP] Free before/after free: ");
    Serial::write_dec(static_cast<uint32_t>(free_before));
    Serial::write(" / ");
    Serial::write_dec(static_cast<uint32_t>(heap::free_bytes()));
    Serial::putc('\n');

    while (true)
    {
        asm volatile("hlt");
    }
}