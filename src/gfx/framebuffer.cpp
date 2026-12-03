#include "framebuffer.hpp"
#include "multiboot.hpp"
#include "paging.hpp"
#include "pmm.hpp"
#include "serial.hpp"

namespace
{

    gfx::FramebufferInfo g_fb{};

    inline uint32_t align_down_4k(uint32_t addr)
    {
        return addr & ~0xFFFu;
    }

    inline uint32_t align_up_4k(uint32_t addr)
    {
        return (addr + 0xFFFu) & ~0xFFFu;
    }

}

namespace gfx
{

    bool init_from_multiboot(uint32_t mb_addr)
    {
        g_fb = FramebufferInfo{};

        const auto *mb = reinterpret_cast<const multiboot::Info *>(mb_addr);
        if (!mb || (mb->flags & multiboot::INFO_FRAMEBUFFER) == 0)
        {
            Serial::write_line("[FB] No Multiboot framebuffer info provided");
            return false;
        }

        if (mb->framebuffer_addr == 0 || mb->framebuffer_addr > 0xFFFFFFFFull)
        {
            Serial::write_line("[FB] Invalid or out-of-range 32-bit framebuffer address");
            return false;
        }

        if (mb->framebuffer_width == 0 || mb->framebuffer_height == 0 || mb->framebuffer_pitch == 0)
        {
            Serial::write_line("[FB] Invalid framebuffer dimensions/pitch");
            return false;
        }

        g_fb.valid = true;
        g_fb.addr = static_cast<uint32_t>(mb->framebuffer_addr);
        g_fb.pitch = mb->framebuffer_pitch;
        g_fb.width = mb->framebuffer_width;
        g_fb.height = mb->framebuffer_height;
        g_fb.bpp = mb->framebuffer_bpp;
        g_fb.type = mb->framebuffer_type;

        const uint64_t fb_bytes_64 = static_cast<uint64_t>(g_fb.pitch) * static_cast<uint64_t>(g_fb.height);
        const uint32_t fb_bytes = (fb_bytes_64 > 0xFFFFFFFFull) ? 0xFFFFFFFFu : static_cast<uint32_t>(fb_bytes_64);

        pmm::mark_region_used(g_fb.addr, g_fb.addr + fb_bytes);

        const uint32_t map_start = align_down_4k(g_fb.addr);
        const uint32_t map_end = align_up_4k(g_fb.addr + fb_bytes);
        const uint32_t flags = paging::PAGE_PRESENT | paging::PAGE_RW | paging::PAGE_PWT | paging::PAGE_PCD;

        for (uint32_t addr = map_start; addr < map_end; addr += 4096u)
        {
            if (!paging::map_page(addr, addr, flags))
            {
                Serial::write_line("[FB] ERROR: map_page failed");
                g_fb.valid = false;
                return false;
            }
        }

        Serial::write("[FB] Initialized at ");
        Serial::write_hex(g_fb.addr);
        Serial::write(" | ");
        Serial::write_dec(g_fb.width);
        Serial::write("x");
        Serial::write_dec(g_fb.height);
        Serial::write("x");
        Serial::write_dec(static_cast<uint32_t>(g_fb.bpp));
        Serial::write(" | pitch: ");
        Serial::write_dec(g_fb.pitch);
        Serial::putc('\n');

        return true;
    }

    bool is_available()
    {
        return g_fb.valid;
    }

    const FramebufferInfo &info()
    {
        return g_fb;
    }

    void put_pixel(int32_t x, int32_t y, uint32_t color)
    {
        if (!g_fb.valid || x < 0 || y < 0)
        {
            return;
        }
        const uint32_t ux = static_cast<uint32_t>(x);
        const uint32_t uy = static_cast<uint32_t>(y);
        if (ux >= g_fb.width || uy >= g_fb.height)
        {
            return;
        }

        auto *row = reinterpret_cast<uint8_t *>(g_fb.addr) + (uy * g_fb.pitch);
        if (g_fb.bpp == 32)
        {
            reinterpret_cast<uint32_t *>(row)[ux] = color;
        }
        else if (g_fb.bpp == 24)
        {
            uint8_t *px = row + ux * 3u;
            px[0] = static_cast<uint8_t>(color & 0xFFu);
            px[1] = static_cast<uint8_t>((color >> 8) & 0xFFu);
            px[2] = static_cast<uint8_t>((color >> 16) & 0xFFu);
        }
        else if (g_fb.bpp == 16)
        {
            reinterpret_cast<uint16_t *>(row)[ux] = static_cast<uint16_t>(color);
        }
    }

    void clear(uint32_t color)
    {
        if (!g_fb.valid)
        {
            return;
        }

        if (g_fb.bpp == 32 && (g_fb.pitch % 4u) == 0u)
        {
            for (uint32_t y = 0; y < g_fb.height; ++y)
            {
                auto *row = reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(g_fb.addr) + y * g_fb.pitch);
                const uint32_t count = g_fb.width;
                for (uint32_t x = 0; x < count; ++x)
                {
                    row[x] = color;
                }
            }
            return;
        }

        for (uint32_t y = 0; y < g_fb.height; ++y)
        {
            for (uint32_t x = 0; x < g_fb.width; ++x)
            {
                put_pixel(static_cast<int32_t>(x), static_cast<int32_t>(y), color);
            }
        }
    }

    Rect screen_rect()
    {
        if (!g_fb.valid)
        {
            return Rect{};
        }
        return Rect{0, 0, static_cast<int32_t>(g_fb.width), static_cast<int32_t>(g_fb.height)};
    }

    Rect clip_rect(const Rect &r)
    {
        if (!g_fb.valid || r.empty())
        {
            return Rect{};
        }
        return rect_intersect(r, screen_rect());
    }

}
