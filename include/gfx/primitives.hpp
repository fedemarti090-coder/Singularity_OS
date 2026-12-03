#pragma once

#include <stddef.h>
#include <stdint.h>
#include "types.hpp"

namespace gfx
{

    struct Surface
    {
        uint8_t *pixels = nullptr;
        int32_t width = 0;
        int32_t height = 0;
        int32_t pitch = 0;
        uint8_t bpp = 32;

        constexpr Rect bounds() const
        {
            if (!pixels || width <= 0 || height <= 0)
            {
                return Rect{};
            }
            return Rect{0, 0, width, height};
        }

        constexpr Rect clip(const Rect &r) const
        {
            if (!pixels || r.empty())
            {
                return Rect{};
            }
            return rect_intersect(r, bounds());
        }
    };

    Surface framebuffer_surface();

    void put_pixel(Surface &dst, int32_t x, int32_t y, Color color);
    void clear(Surface &dst, Color color);
    void fill_rect(Surface &dst, const Rect &rect, Color color);
    void draw_rect_outline(Surface &dst, const Rect &rect, Color color, int32_t thickness = 1);
    void blit_rect(Surface &dst, int32_t dst_x, int32_t dst_y, const Surface &src, const Rect &src_rect);

}