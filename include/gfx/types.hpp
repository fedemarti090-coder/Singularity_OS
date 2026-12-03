#pragma once

#include <stdint.h>

namespace gfx
{

    struct Vec2i
    {
        int32_t x = 0;
        int32_t y = 0;

        constexpr Vec2i() = default;
        constexpr Vec2i(int32_t px, int32_t py) : x(px), y(py) {}

        constexpr Vec2i operator+(const Vec2i &rhs) const
        {
            return Vec2i{x + rhs.x, y + rhs.y};
        }

        constexpr Vec2i operator-(const Vec2i &rhs) const
        {
            return Vec2i{x - rhs.x, y - rhs.y};
        }

        constexpr Vec2i &operator+=(const Vec2i &rhs)
        {
            x += rhs.x;
            y += rhs.y;
            return *this;
        }

        constexpr Vec2i &operator-=(const Vec2i &rhs)
        {
            x -= rhs.x;
            y -= rhs.y;
            return *this;
        }

        constexpr bool operator==(const Vec2i &rhs) const
        {
            return x == rhs.x && y == rhs.y;
        }

        constexpr bool operator!=(const Vec2i &rhs) const
        {
            return !(*this == rhs);
        }
    };

    struct Color
    {
        uint32_t value = 0x00000000u;

        constexpr Color() = default;
        constexpr explicit Color(uint32_t argb_or_rgb) : value(argb_or_rgb) {}

        static constexpr Color rgb(uint8_t r, uint8_t g, uint8_t b)
        {
            return Color{
                (static_cast<uint32_t>(r) << 16) |
                (static_cast<uint32_t>(g) << 8) |
                (static_cast<uint32_t>(b))};
        }

        static constexpr Color argb(uint8_t a, uint8_t r, uint8_t g, uint8_t b)
        {
            return Color{
                (static_cast<uint32_t>(a) << 24) |
                (static_cast<uint32_t>(r) << 16) |
                (static_cast<uint32_t>(g) << 8) |
                (static_cast<uint32_t>(b))};
        }

        constexpr uint8_t a() const { return static_cast<uint8_t>((value >> 24) & 0xFFu); }
        constexpr uint8_t r() const { return static_cast<uint8_t>((value >> 16) & 0xFFu); }
        constexpr uint8_t g() const { return static_cast<uint8_t>((value >> 8) & 0xFFu); }
        constexpr uint8_t b() const { return static_cast<uint8_t>(value & 0xFFu); }

        constexpr operator uint32_t() const { return value; }
    };

    struct Rect
    {
        int32_t x = 0;
        int32_t y = 0;
        int32_t w = 0;
        int32_t h = 0;

        constexpr Rect() = default;
        constexpr Rect(int32_t rx, int32_t ry, int32_t rw, int32_t rh)
            : x(rx), y(ry), w(rw), h(rh) {}

        constexpr bool empty() const
        {
            return w <= 0 || h <= 0;
        }

        constexpr int32_t left() const { return x; }
        constexpr int32_t top() const { return y; }
        constexpr int32_t right() const { return x + w; }
        constexpr int32_t bottom() const { return y + h; }

        constexpr bool contains(int32_t px, int32_t py) const
        {
            if (empty())
                return false;
            return px >= left() && px < right() && py >= top() && py < bottom();
        }

        constexpr bool contains(Vec2i pt) const
        {
            return contains(pt.x, pt.y);
        }

        constexpr Rect translated(int32_t dx, int32_t dy) const
        {
            return Rect{x + dx, y + dy, w, h};
        }

        constexpr Rect translated(Vec2i delta) const
        {
            return Rect{x + delta.x, y + delta.y, w, h};
        }

        constexpr Rect inset(int32_t pad_x, int32_t pad_y) const
        {
            const int32_t nw = w - pad_x * 2;
            const int32_t nh = h - pad_y * 2;
            return Rect{
                x + pad_x,
                y + pad_y,
                (nw > 0) ? nw : 0,
                (nh > 0) ? nh : 0};
        }

        constexpr bool operator==(const Rect &rhs) const
        {
            return x == rhs.x && y == rhs.y && w == rhs.w && h == rhs.h;
        }

        constexpr bool operator!=(const Rect &rhs) const
        {
            return !(*this == rhs);
        }
    };

    constexpr Rect rect_from_bounds(int32_t left, int32_t top, int32_t right, int32_t bottom)
    {
        const int32_t rw = right - left;
        const int32_t rh = bottom - top;
        return Rect{
            left,
            top,
            (rw > 0) ? rw : 0,
            (rh > 0) ? rh : 0};
    }

    constexpr Rect rect_intersect(const Rect &a, const Rect &b)
    {
        if (a.empty() || b.empty())
        {
            return Rect{};
        }
        const int32_t l = (a.left() > b.left()) ? a.left() : b.left();
        const int32_t t = (a.top() > b.top()) ? a.top() : b.top();
        const int32_t r = (a.right() < b.right()) ? a.right() : b.right();
        const int32_t bot = (a.bottom() < b.bottom()) ? a.bottom() : b.bottom();
        return rect_from_bounds(l, t, r, bot);
    }

    constexpr Rect rect_union(const Rect &a, const Rect &b)
    {
        if (a.empty())
            return b.empty() ? Rect{} : b;
        if (b.empty())
            return a;
        const int32_t l = (a.left() < b.left()) ? a.left() : b.left();
        const int32_t t = (a.top() < b.top()) ? a.top() : b.top();
        const int32_t r = (a.right() > b.right()) ? a.right() : b.right();
        const int32_t bot = (a.bottom() > b.bottom()) ? a.bottom() : b.bottom();
        return rect_from_bounds(l, t, r, bot);
    }

}