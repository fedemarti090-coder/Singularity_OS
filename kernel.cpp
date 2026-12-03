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
#include "backbuffer.hpp"
#include "background.hpp"

extern "C" uint8_t __kernel_start;
extern "C" uint8_t __kernel_end;

namespace
{

    alignas(4096) uint8_t g_heap_pool[24u * 1024u * 1024u];

    void run_adaptive_background_demo(gfx::Surface &fb)
    {
        using namespace gfx;

        const FramebufferInfo &info = gfx::info();
        Backbuffer bb;
        int32_t cur_w = static_cast<int32_t>(info.width);
        int32_t cur_h = static_cast<int32_t>(info.height);
        int32_t cur_pitch = static_cast<int32_t>(info.pitch);
        uint8_t cur_bpp = info.bpp;

        if (!bb.init(cur_w, cur_h, cur_pitch, cur_bpp))
        {
            return;
        }

        BackgroundRenderer bg;
        BackgroundConfig cfg{};
        cfg.mode = BackgroundMode::ImageInitrd;
        cfg.primary = Color::rgb(0x09, 0x0C, 0x12);
        cfg.secondary = Color::rgb(0x14, 0x1D, 0x2B);
        cfg.accent = Color::rgb(0x1E, 0x29, 0x3B);
        cfg.grid_step = 40;
        cfg.image_name = "wallpaper.bmp";
        cfg.keep_aspect_cover = false;
        bg.configure(cfg);

        bg.render(bb.surface());
        bb.present(fb);

        while (true)
        {
            const FramebufferInfo &now = gfx::info();
            const int32_t nw = static_cast<int32_t>(now.width);
            const int32_t nh = static_cast<int32_t>(now.height);
            const int32_t npitch = static_cast<int32_t>(now.pitch);
            const uint8_t nbpp = now.bpp;

            if (nw != cur_w || nh != cur_h || npitch != cur_pitch || nbpp != cur_bpp)
            {
                if (bb.resize(nw, nh, npitch, nbpp))
                {
                    cur_w = nw;
                    cur_h = nh;
                    cur_pitch = npitch;
                    cur_bpp = nbpp;
                    bg.render(bb.surface());
                    bb.present(fb);
                }
            }
            asm volatile("hlt");
        }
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

    paging::init(256u * 1024u * 1024u);
    heap::init(reinterpret_cast<uint32_t>(&g_heap_pool[0]), sizeof(g_heap_pool));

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

    if (gfx::init_from_multiboot(mb_addr))
    {
        gfx::Surface fb = gfx::framebuffer_surface();
        run_adaptive_background_demo(fb);
    }

    while (true)
    {
        asm volatile("hlt");
    }
}