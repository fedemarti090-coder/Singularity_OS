#pragma once

#include <stddef.h>
#include <stdint.h>
#include "types.hpp"

namespace gfx
{

    struct FramebufferInfo
    {
        bool valid;
        uint32_t addr;
        uint32_t pitch;
        uint32_t width;
        uint32_t height;
        uint8_t bpp;
        uint8_t type;
    };

    bool init_from_multiboot(uint32_t mb_addr);
    bool is_available();
    const FramebufferInfo &info();

    Rect screen_rect();
    Rect clip_rect(const Rect &r);

    void put_pixel(int32_t x, int32_t y, uint32_t color);
    void clear(uint32_t color);

}