#include "backbuffer.hpp"
#include "heap.hpp"
#include "memory.hpp"
#include "serial.hpp"

namespace
{

    inline size_t compute_buffer_bytes(int32_t height, int32_t pitch)
    {
        if (height <= 0 || pitch <= 0)
        {
            return 0u;
        }
        const uint64_t total = static_cast<uint64_t>(height) * static_cast<uint64_t>(pitch);
        if (total == 0u || total > 0x3FFFFFFFull)
        {
            return 0u;
        }
        return static_cast<size_t>(total);
    }

    void copy_surface_region(const gfx::Surface &dst, int32_t dst_x, int32_t dst_y,
                             const gfx::Surface &src, const gfx::Rect &clipped_src)
    {
        if (!dst.pixels || !src.pixels || clipped_src.empty())
        {
            return;
        }

        const int32_t sx0 = clipped_src.left();
        const int32_t sy0 = clipped_src.top();
        const int32_t w = clipped_src.w;
        const int32_t h = clipped_src.h;

        if (dst.bpp == src.bpp && dst.bpp == 32 &&
            (static_cast<uint32_t>(dst.pitch) % 4u) == 0u &&
            (static_cast<uint32_t>(src.pitch) % 4u) == 0u)
        {
            for (int32_t row = 0; row < h; ++row)
            {
                auto *d_row = reinterpret_cast<uint32_t *>(
                    dst.pixels + static_cast<size_t>(dst_y + row) * static_cast<size_t>(dst.pitch));
                const auto *s_row = reinterpret_cast<const uint32_t *>(
                    src.pixels + static_cast<size_t>(sy0 + row) * static_cast<size_t>(src.pitch));
                for (int32_t col = 0; col < w; ++col)
                {
                    d_row[dst_x + col] = s_row[sx0 + col];
                }
            }
            return;
        }

        const uint8_t bytes_per_px = static_cast<uint8_t>(src.bpp / 8u);
        if (bytes_per_px == 0u || dst.bpp != src.bpp)
        {
            gfx::blit_rect(const_cast<gfx::Surface &>(dst), dst_x, dst_y, src, clipped_src);
            return;
        }

        const size_t row_bytes = static_cast<size_t>(w) * static_cast<size_t>(bytes_per_px);
        for (int32_t row = 0; row < h; ++row)
        {
            uint8_t *d_ptr = dst.pixels +
                             static_cast<size_t>(dst_y + row) * static_cast<size_t>(dst.pitch) +
                             static_cast<size_t>(dst_x) * static_cast<size_t>(bytes_per_px);
            const uint8_t *s_ptr = src.pixels +
                                   static_cast<size_t>(sy0 + row) * static_cast<size_t>(src.pitch) +
                                   static_cast<size_t>(sx0) * static_cast<size_t>(bytes_per_px);
            memcpy(d_ptr, s_ptr, row_bytes);
        }
    }

}

namespace gfx
{

    Backbuffer::~Backbuffer()
    {
        destroy();
    }

    Backbuffer::Backbuffer(Backbuffer &&other) noexcept
        : m_buffer(other.m_buffer),
          m_bytes(other.m_bytes),
          m_surface(other.m_surface)
    {
        other.m_buffer = nullptr;
        other.m_bytes = 0;
        other.m_surface = Surface{};
    }

    Backbuffer &Backbuffer::operator=(Backbuffer &&other) noexcept
    {
        if (this != &other)
        {
            destroy();
            m_buffer = other.m_buffer;
            m_bytes = other.m_bytes;
            m_surface = other.m_surface;
            other.m_buffer = nullptr;
            other.m_bytes = 0;
            other.m_surface = Surface{};
        }
        return *this;
    }

    bool Backbuffer::init(int32_t width, int32_t height, int32_t pitch, uint8_t bpp)
    {
        destroy();

        if (width <= 0 || height <= 0 || pitch <= 0)
        {
            return false;
        }
        if (bpp != 16 && bpp != 24 && bpp != 32)
        {
            return false;
        }

        const size_t bytes = compute_buffer_bytes(height, pitch);
        if (bytes == 0u)
        {
            Serial::write_line("[BB] Invalid or excessive backbuffer size");
            return false;
        }

        void *raw = heap::alloc(bytes);
        if (!raw)
        {
            Serial::write_line("[BB] ERROR: heap::alloc failed");
            return false;
        }

        memset(raw, 0, bytes);

        m_buffer = static_cast<uint8_t *>(raw);
        m_bytes = bytes;
        m_surface.pixels = m_buffer;
        m_surface.width = width;
        m_surface.height = height;
        m_surface.pitch = pitch;
        m_surface.bpp = bpp;

        Serial::write("[BB] Allocated ");
        Serial::write_dec(static_cast<uint32_t>(m_bytes / 1024u));
        Serial::write(" KB (");
        Serial::write_dec(static_cast<uint32_t>(width));
        Serial::write("x");
        Serial::write_dec(static_cast<uint32_t>(height));
        Serial::write(", pitch=");
        Serial::write_dec(static_cast<uint32_t>(pitch));
        Serial::write_line(")");

        return true;
    }

    bool Backbuffer::resize(int32_t width, int32_t height, int32_t pitch, uint8_t bpp)
    {
        if (valid() &&
            m_surface.width == width &&
            m_surface.height == height &&
            m_surface.pitch == pitch &&
            m_surface.bpp == bpp)
        {
            return true;
        }
        return init(width, height, pitch, bpp);
    }

    void Backbuffer::destroy()
    {
        if (m_buffer)
        {
            heap::free(m_buffer);
            m_buffer = nullptr;
        }
        m_bytes = 0;
        m_surface = Surface{};
    }

    bool Backbuffer::valid() const
    {
        return m_buffer != nullptr && m_bytes > 0 && m_surface.width > 0 && m_surface.height > 0;
    }

    int32_t Backbuffer::width() const
    {
        return m_surface.width;
    }

    int32_t Backbuffer::height() const
    {
        return m_surface.height;
    }

    int32_t Backbuffer::pitch() const
    {
        return m_surface.pitch;
    }

    uint8_t Backbuffer::bpp() const
    {
        return m_surface.bpp;
    }

    size_t Backbuffer::size_bytes() const
    {
        return m_bytes;
    }

    Surface &Backbuffer::surface()
    {
        return m_surface;
    }

    const Surface &Backbuffer::surface() const
    {
        return m_surface;
    }

    void Backbuffer::clear(Color color)
    {
        if (!valid())
        {
            return;
        }
        gfx::clear(m_surface, color);
    }

    void Backbuffer::present(const Surface &target)
    {
        if (!valid() || !target.pixels)
        {
            return;
        }
        present_rect(target, m_surface.bounds());
    }

    void Backbuffer::present_rect(const Surface &target, const Rect &dirty_rect)
    {
        if (!valid() || !target.pixels || dirty_rect.empty())
        {
            return;
        }

        const Rect clipped_src = rect_intersect(dirty_rect, m_surface.bounds());
        if (clipped_src.empty())
        {
            return;
        }

        const Rect clipped_dst = rect_intersect(clipped_src, target.bounds());
        if (clipped_dst.empty())
        {
            return;
        }

        const Rect final_src{
            clipped_dst.left(),
            clipped_dst.top(),
            clipped_dst.w,
            clipped_dst.h};

        copy_surface_region(target, clipped_dst.left(), clipped_dst.top(), m_surface, final_src);
    }

}