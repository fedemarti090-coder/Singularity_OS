#include "primitives.hpp"
#include "framebuffer.hpp"
#include "memory.hpp"

namespace
{

    inline uint8_t *row_ptr(const gfx::Surface &s, int32_t y)
    {
        return s.pixels + static_cast<size_t>(y) * static_cast<size_t>(s.pitch);
    }

    void write_pixel_unchecked(const gfx::Surface &s, int32_t x, int32_t y, uint32_t val)
    {
        uint8_t *row = row_ptr(s, y);
        if (s.bpp == 32)
        {
            reinterpret_cast<uint32_t *>(row)[x] = val;
        }
        else if (s.bpp == 24)
        {
            uint8_t *px = row + static_cast<size_t>(x) * 3u;
            px[0] = static_cast<uint8_t>(val & 0xFFu);
            px[1] = static_cast<uint8_t>((val >> 8) & 0xFFu);
            px[2] = static_cast<uint8_t>((val >> 16) & 0xFFu);
        }
        else if (s.bpp == 16)
        {
            reinterpret_cast<uint16_t *>(row)[x] = static_cast<uint16_t>(val);
        }
    }

    uint32_t read_pixel_unchecked(const gfx::Surface &s, int32_t x, int32_t y)
    {
        const uint8_t *row = s.pixels + static_cast<size_t>(y) * static_cast<size_t>(s.pitch);
        if (s.bpp == 32)
        {
            return reinterpret_cast<const uint32_t *>(row)[x];
        }
        else if (s.bpp == 24)
        {
            const uint8_t *px = row + static_cast<size_t>(x) * 3u;
            return static_cast<uint32_t>(px[0]) |
                   (static_cast<uint32_t>(px[1]) << 8) |
                   (static_cast<uint32_t>(px[2]) << 16);
        }
        else if (s.bpp == 16)
        {
            return static_cast<uint32_t>(reinterpret_cast<const uint16_t *>(row)[x]);
        }
        return 0u;
    }

}

namespace gfx
{

    Surface framebuffer_surface()
    {
        if (!is_available())
        {
            return Surface{};
        }
        const FramebufferInfo &fb = info();
        return Surface{
            reinterpret_cast<uint8_t *>(fb.addr),
            static_cast<int32_t>(fb.width),
            static_cast<int32_t>(fb.height),
            static_cast<int32_t>(fb.pitch),
            fb.bpp};
    }

    void put_pixel(Surface &dst, int32_t x, int32_t y, Color color)
    {
        if (!dst.pixels || dst.width <= 0 || dst.height <= 0)
        {
            return;
        }
        if (x < 0 || y < 0 || x >= dst.width || y >= dst.height)
        {
            return;
        }
        write_pixel_unchecked(dst, x, y, color.value);
    }

    void clear(Surface &dst, Color color)
    {
        if (!dst.pixels || dst.width <= 0 || dst.height <= 0)
        {
            return;
        }
        fill_rect(dst, dst.bounds(), color);
    }

    void fill_rect(Surface &dst, const Rect &rect, Color color)
    {
        const Rect clipped = dst.clip(rect);
        if (clipped.empty())
        {
            return;
        }

        const int32_t x0 = clipped.left();
        const int32_t y0 = clipped.top();
        const int32_t x1 = clipped.right();
        const int32_t y1 = clipped.bottom();

        if (dst.bpp == 32 && (static_cast<uint32_t>(dst.pitch) % 4u) == 0u)
        {
            const uint32_t val = color.value;
            for (int32_t y = y0; y < y1; ++y)
            {
                auto *row = reinterpret_cast<uint32_t *>(row_ptr(dst, y));
                for (int32_t x = x0; x < x1; ++x)
                {
                    row[x] = val;
                }
            }
            return;
        }

        for (int32_t y = y0; y < y1; ++y)
        {
            for (int32_t x = x0; x < x1; ++x)
            {
                write_pixel_unchecked(dst, x, y, color.value);
            }
        }
    }

    void draw_rect_outline(Surface &dst, const Rect &rect, Color color, int32_t thickness)
    {
        if (!dst.pixels || rect.empty() || thickness <= 0)
        {
            return;
        }

        int32_t t = thickness;
        if (t * 2 > rect.w)
            t = rect.w / 2;
        if (t * 2 > rect.h)
            t = rect.h / 2;
        if (t <= 0)
        {
            t = 1;
        }

        fill_rect(dst, Rect{rect.x, rect.y, rect.w, t}, color);
        fill_rect(dst, Rect{rect.x, rect.bottom() - t, rect.w, t}, color);

        const int32_t inner_h = rect.h - t * 2;
        if (inner_h > 0)
        {
            fill_rect(dst, Rect{rect.x, rect.y + t, t, inner_h}, color);
            fill_rect(dst, Rect{rect.right() - t, rect.y + t, t, inner_h}, color);
        }
    }

    void blit_rect(Surface &dst, int32_t dst_x, int32_t dst_y, const Surface &src, const Rect &src_rect)
    {
        if (!dst.pixels || !src.pixels || dst.width <= 0 || dst.height <= 0 || src.width <= 0 || src.height <= 0)
        {
            return;
        }

        Rect s_clip = rect_intersect(src_rect, src.bounds());
        if (s_clip.empty())
        {
            return;
        }

        const int32_t adj_dx = dst_x + (s_clip.left() - src_rect.left());
        const int32_t adj_dy = dst_y + (s_clip.top() - src_rect.top());

        Rect d_target{adj_dx, adj_dy, s_clip.w, s_clip.h};
        Rect d_clip = dst.clip(d_target);
        if (d_clip.empty())
        {
            return;
        }

        const int32_t src_x0 = s_clip.left() + (d_clip.left() - d_target.left());
        const int32_t src_y0 = s_clip.top() + (d_clip.top() - d_target.top());

        const int32_t dst_x0 = d_clip.left();
        const int32_t dst_y0 = d_clip.top();
        const int32_t w = d_clip.w;
        const int32_t h = d_clip.h;

        if (dst.bpp == src.bpp && dst.bpp == 32 &&
            (static_cast<uint32_t>(dst.pitch) % 4u) == 0u &&
            (static_cast<uint32_t>(src.pitch) % 4u) == 0u)
        {
            for (int32_t row = 0; row < h; ++row)
            {
                auto *d_row = reinterpret_cast<uint32_t *>(row_ptr(dst, dst_y0 + row));
                const auto *s_row = reinterpret_cast<const uint32_t *>(src.pixels + static_cast<size_t>(src_y0 + row) * static_cast<size_t>(src.pitch));
                for (int32_t col = 0; col < w; ++col)
                {
                    d_row[dst_x0 + col] = s_row[src_x0 + col];
                }
            }
            return;
        }

        for (int32_t row = 0; row < h; ++row)
        {
            for (int32_t col = 0; col < w; ++col)
            {
                const uint32_t v = read_pixel_unchecked(src, src_x0 + col, src_y0 + row);
                write_pixel_unchecked(dst, dst_x0 + col, dst_y0 + row, v);
            }
        }
    }

}