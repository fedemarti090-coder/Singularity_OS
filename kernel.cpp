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
#include "dirty_rect.hpp"

extern "C" uint8_t __kernel_start;
extern "C" uint8_t __kernel_end;

namespace
{

    alignas(4096) uint8_t g_heap_pool[24u * 1024u * 1024u];

    void run_dirty_rect_demo(gfx::Surface &fb)
    {
        using namespace gfx;

        const FramebufferInfo &info = gfx::info();
        Backbuffer bb;
        const int32_t w = static_cast<int32_t>(info.width);
        const int32_t h = static_cast<int32_t>(info.height);
        const int32_t pitch = static_cast<int32_t>(info.pitch);

        if (!bb.init(w, h, pitch, info.bpp))
        {
            return;
        }

        Surface &back = bb.surface();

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

        DirtyRectList dirty;
        dirty.mark_full();
        bg.render(back);
        present_dirty(fb, bb, dirty);

        Rect panel{w / 4, h / 4, w / 5, h / 6};
        int32_t dx = 24;
        int32_t dy = 16;

        for (int step = 0; step < 16; ++step)
        {
            Rect old_panel = panel;
            int32_t next_x = panel.x + dx;
            int32_t next_y = panel.y + dy;

            if (next_x < 0 || (next_x + panel.w) > w)
            {
                dx = -dx;
                next_x = panel.x + dx;
            }
            if (next_y < 0 || (next_y + panel.h) > h)
            {
                dy = -dy;
                next_y = panel.y + dy;
            }

            panel.x = next_x;
            panel.y = next_y;

            dirty.invalidate_moved(old_panel, panel, w, h);

            for (size_t i = 0u; i < dirty.count(); ++i)
            {
                bg.render_region(back, dirty.at(i));
            }

            fill_rect(back, panel, Color::rgb(0x11, 0x16, 0x22));
            draw_rect_outline(back, panel, Color::rgb(0x32, 0xD7, 0x4B), 2);

            present_dirty(fb, bb, dirty);

            for (volatile uint32_t delay = 0; delay < 4000000u;)
            {
                delay = delay + 1u;
            }
        }
    }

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
                {
                    continue;
                }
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
        run_dirty_rect_demo(fb);
    }

    while (true)
    {
        asm volatile("hlt");
    }
}