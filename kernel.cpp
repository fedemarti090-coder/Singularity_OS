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
#include "multiboot.hpp"
#include "initrd.hpp"
#include "framebuffer.hpp"
#include "types.hpp"
#include "primitives.hpp"

extern "C" uint8_t __kernel_start;
extern "C" uint8_t __kernel_end;

namespace
{

    alignas(4096) uint8_t g_heap_pool[4u * 1024u * 1024u];

    inline uint64_t read_tsc()
    {
        uint64_t tsc = 0;
        asm volatile("rdtsc" : "=A"(tsc) : : "memory");
        return tsc;
    }

    inline uint64_t read_tsc_serialized()
    {
        uint32_t lo = 0;
        uint32_t hi = 0;
        asm volatile(
            "cpuid\n\t"
            "rdtsc"
            : "=a"(lo), "=d"(hi)
            : "a"(0)
            : "ebx", "ecx", "memory");
        return (static_cast<uint64_t>(hi) << 32) | static_cast<uint64_t>(lo);
    }

    void print_u64_dec(uint64_t v)
    {
        if (v == 0)
        {
            Serial::putc('0');
            return;
        }
        char buf[24];
        int idx = 0;
        while (v > 0 && idx < 23)
        {
            uint64_t q = v / 10u;
            uint64_t r = v - q * 10u;
            buf[idx++] = static_cast<char>('0' + static_cast<int>(r));
            v = q;
        }
        for (int i = idx - 1; i >= 0; --i)
        {
            Serial::putc(buf[i]);
        }
    }

    void run_primitives_demo_and_bench(gfx::Surface &fb)
    {
        using namespace gfx;

        // Warm-up per evitare il primo cold-miss / TLB fill sporco nella prima misura
        clear(fb, Color::rgb(0x11, 0x15, 0x1C));

        constexpr uint32_t CLEAR_ITERS = 16u;
        uint64_t clear_total = 0;
        for (uint32_t i = 0; i < CLEAR_ITERS; ++i)
        {
            uint64_t t0 = read_tsc_serialized();
            clear(fb, (i & 1u) ? Color::rgb(0x11, 0x15, 0x1C) : Color::rgb(0x12, 0x16, 0x1E));
            uint64_t t1 = read_tsc_serialized();
            if (t1 >= t0)
            {
                clear_total += (t1 - t0);
            }
        }
        const uint64_t clear_avg = clear_total / CLEAR_ITERS;

        Rect bench_rect{120, 120, 640, 480};
        fill_rect(fb, bench_rect, Color::rgb(0x1B, 0x22, 0x2E));

        constexpr uint32_t RECT_ITERS = 64u;
        uint64_t rect_total = 0;
        for (uint32_t i = 0; i < RECT_ITERS; ++i)
        {
            uint64_t t0 = read_tsc_serialized();
            fill_rect(fb, bench_rect, (i & 1u) ? Color::rgb(0x1B, 0x22, 0x2E) : Color::rgb(0x1E, 0x26, 0x34));
            uint64_t t1 = read_tsc_serialized();
            if (t1 >= t0)
            {
                rect_total += (t1 - t0);
            }
        }
        const uint64_t rect_avg = rect_total / RECT_ITERS;

        Serial::write("[BENCH] clear (1024x768) avg cycles: ");
        print_u64_dec(clear_avg);
        Serial::write(" | fill_rect (640x480) avg cycles: ");
        print_u64_dec(rect_avg);
        Serial::putc('\n');

        // Scena finale visiva di verifica
        clear(fb, Color::rgb(0x11, 0x15, 0x1C));

        Rect win{-40, 80, 420, 280};
        fill_rect(fb, win, Color::rgb(0x1B, 0x22, 0x2E));
        draw_rect_outline(fb, win, Color::rgb(0x32, 0xD7, 0x4B), 2);

        Rect titlebar{win.x + 2, win.y + 2, win.w - 4, 28};
        fill_rect(fb, titlebar, Color::rgb(0x26, 0x30, 0x42));

        constexpr int32_t SW = 64;
        constexpr int32_t SH = 64;
        uint32_t sprite_buf[SW * SH];
        for (int32_t y = 0; y < SH; ++y)
        {
            for (int32_t x = 0; x < SW; ++x)
            {
                bool checker = (((x / 8) + (y / 8)) & 1) == 0;
                uint8_t r = checker ? 0xFF : 0x20;
                uint8_t g = static_cast<uint8_t>((y * 255) / SH);
                uint8_t b = checker ? 0x6B : 0xD0;
                sprite_buf[y * SW + x] = Color::rgb(r, g, b).value;
            }
        }

        Surface spr{
            reinterpret_cast<uint8_t *>(sprite_buf),
            SW,
            SH,
            SW * 4,
            32};

        blit_rect(fb, win.x + 60, win.y + 50, spr, spr.bounds());
        blit_rect(fb, 990, 200, spr, Rect{8, 8, 48, 48});
    }

}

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

    const auto *mb = reinterpret_cast<const multiboot::Info *>(mb_addr);
    if (mb && (mb->flags & multiboot::INFO_MODS) != 0 && mb->mods_count > 0 && mb->mods_addr != 0)
    {
        const auto *mods = reinterpret_cast<const multiboot::Module *>(mb->mods_addr);
        for (uint32_t i = 0; i < mb->mods_count; ++i)
        {
            pmm::mark_region_used(mods[i].mod_start, mods[i].mod_end);
        }
    }

    paging::init(128u * 1024u * 1024u);
    heap::init(reinterpret_cast<uint32_t>(&g_heap_pool[0]), sizeof(g_heap_pool));

    if (gfx::init_from_multiboot(mb_addr))
    {
        gfx::Surface fb = gfx::framebuffer_surface();
        run_primitives_demo_and_bench(fb);
    }

    if (initrd::init(mb_addr))
    {
        size_t sz = 0;
        const uint8_t *data = initrd::find_file("hello.txt", &sz);
        if (data && sz > 0)
        {
            Serial::write("[INITRD] hello.txt (");
            Serial::write_dec(static_cast<uint32_t>(sz));
            Serial::write(" bytes): ");
            for (size_t i = 0; i < sz; ++i)
            {
                char c = static_cast<char>(data[i]);
                if (c == '\r')
                    continue;
                Serial::putc(c);
            }
            if (data[sz - 1] != '\n')
            {
                Serial::putc('\n');
            }
        }
    }

    while (true)
    {
        asm volatile("hlt");
    }
}