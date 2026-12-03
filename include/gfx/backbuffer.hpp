#pragma once

#include <stddef.h>
#include <stdint.h>
#include "types.hpp"
#include "primitives.hpp"

namespace gfx
{

    class Backbuffer
    {
    public:
        Backbuffer() = default;
        ~Backbuffer();

        Backbuffer(const Backbuffer &) = delete;
        Backbuffer &operator=(const Backbuffer &) = delete;

        Backbuffer(Backbuffer &&other) noexcept;
        Backbuffer &operator=(Backbuffer &&other) noexcept;

        bool init(int32_t width, int32_t height, int32_t pitch, uint8_t bpp = 32);
        bool resize(int32_t width, int32_t height, int32_t pitch, uint8_t bpp = 32);
        void destroy();

        bool valid() const;
        int32_t width() const;
        int32_t height() const;
        int32_t pitch() const;
        uint8_t bpp() const;
        size_t size_bytes() const;

        Surface &surface();
        const Surface &surface() const;

        void clear(Color color);
        void present(const Surface &target);
        void present_rect(const Surface &target, const Rect &dirty_rect);

    private:
        uint8_t *m_buffer = nullptr;
        size_t m_bytes = 0;
        Surface m_surface{};
    };

} 