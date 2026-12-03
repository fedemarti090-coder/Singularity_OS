#include "background.hpp"
#include "initrd.hpp"
#include "heap.hpp"
#include "memory.hpp"
#include "serial.hpp"

namespace {

inline uint16_t read_u16_le(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) |
           (static_cast<uint16_t>(p[1]) << 8);
}

inline uint32_t read_u32_le(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

inline int32_t read_i32_le(const uint8_t* p) {
    return static_cast<int32_t>(read_u32_le(p));
}

// Divisione 64-bit / 32-bit con quoziente a 32-bit senza __udivdi3
inline uint32_t div64_32(uint64_t num, uint32_t den) {
    if (den == 0u) {
        return 0u;
    }
    const uint32_t lo = static_cast<uint32_t>(num & 0xFFFFFFFFull);
    const uint32_t hi = static_cast<uint32_t>(num >> 32);
    if (hi >= den) {
        return 0xFFFFFFFFu;
    }
    uint32_t q = 0u;
    uint32_t rem = 0u;
    asm volatile(
        "divl %2"
        : "=a"(q), "=d"(rem)
        : "r"(den), "a"(lo), "d"(hi)
    );
    return q;
}

inline uint32_t lerp_color_u32(gfx::Color c0, gfx::Color c1, int32_t num, int32_t den) {
    if (den <= 0 || num <= 0) {
        return c0.value;
    }
    if (num >= den) {
        return c1.value;
    }
    const int32_t r0 = c0.r();
    const int32_t g0 = c0.g();
    const int32_t b0 = c0.b();

    const int32_t r1 = c1.r();
    const int32_t g1 = c1.g();
    const int32_t b1 = c1.b();

    const uint8_t r = static_cast<uint8_t>(r0 + ((r1 - r0) * num) / den);
    const uint8_t g = static_cast<uint8_t>(g0 + ((g1 - g0) * num) / den);
    const uint8_t b = static_cast<uint8_t>(b0 + ((b1 - b0) * num) / den);

    return gfx::Color::rgb(r, g, b).value;
}

} // namespace

namespace gfx {

BackgroundRenderer::~BackgroundRenderer() {
    unload_image();
}

void BackgroundRenderer::configure(const BackgroundConfig& cfg) {
    m_cfg = cfg;
    if (m_cfg.grid_step < 8) {
        m_cfg.grid_step = 8;
    }
    if (m_cfg.mode == BackgroundMode::ImageInitrd && m_cfg.image_name && !m_img_pixels) {
        load_bmp_from_initrd(m_cfg.image_name);
    }
}

const BackgroundConfig& BackgroundRenderer::config() const {
    return m_cfg;
}

void BackgroundRenderer::unload_image() {
    if (m_img_pixels) {
        heap::free(m_img_pixels);
        m_img_pixels = nullptr;
    }
    m_img_w = 0;
    m_img_h = 0;
}

bool BackgroundRenderer::has_image() const {
    return m_img_pixels != nullptr && m_img_w > 0 && m_img_h > 0;
}

bool BackgroundRenderer::load_bmp_from_initrd(const char* filename) {
    unload_image();
    if (!filename) {
        return false;
    }

    size_t file_size = 0;
    const uint8_t* data = initrd::find_file(filename, &file_size);
    if (!data || file_size < 54u) {
        Serial::write("[BG] BMP not found or too small in initrd: ");
        Serial::write_line(filename);
        return false;
    }

    if (data[0] != 'B' || data[1] != 'M') {
        Serial::write_line("[BG] Invalid BMP signature");
        return false;
    }

    const uint32_t pixel_offset = read_u32_le(data + 10);
    const uint32_t dib_size     = read_u32_le(data + 14);
    if (dib_size < 40u || pixel_offset >= file_size) {
        Serial::write_line("[BG] Unsupported BMP DIB header");
        return false;
    }

    const int32_t  raw_w       = read_i32_le(data + 18);
    const int32_t  raw_h       = read_i32_le(data + 22);
    const uint16_t planes      = read_u16_le(data + 26);
    const uint16_t bpp         = read_u16_le(data + 28);
    const uint32_t compression = read_u32_le(data + 30);

    if (planes != 1u || compression != 0u || (bpp != 24u && bpp != 32u)) {
        Serial::write_line("[BG] Only uncompressed 24/32-bit BMP supported");
        return false;
    }

    if (raw_w <= 0 || raw_h == 0 || raw_w > 4096 || raw_h > 4096 || raw_h < -4096) {
        Serial::write_line("[BG] BMP dimensions out of supported range");
        return false;
    }

    const bool top_down = (raw_h < 0);
    const int32_t w = raw_w;
    const int32_t h = top_down ? -raw_h : raw_h;

    const uint32_t bytes_per_px = bpp / 8u;
    const uint32_t row_stride   = ((static_cast<uint32_t>(w) * bytes_per_px + 3u) & ~3u);
    const uint64_t needed_bytes = static_cast<uint64_t>(pixel_offset) +
                                  static_cast<uint64_t>(row_stride) * static_cast<uint64_t>(h);

    if (needed_bytes > file_size) {
        Serial::write_line("[BG] Truncated BMP pixel data");
        return false;
    }

    const size_t out_bytes = static_cast<size_t>(w) * static_cast<size_t>(h) * sizeof(uint32_t);
    auto* decoded = static_cast<uint32_t*>(heap::alloc(out_bytes));
    if (!decoded) {
        Serial::write_line("[BG] Failed to allocate heap for BMP");
        return false;
    }

    for (int32_t y = 0; y < h; ++y) {
        const int32_t src_y = top_down ? y : (h - 1 - y);
        const uint8_t* src_row = data + pixel_offset + static_cast<size_t>(src_y) * row_stride;
        uint32_t* dst_row = decoded + static_cast<size_t>(y) * static_cast<size_t>(w);

        for (int32_t x = 0; x < w; ++x) {
            const uint8_t* px = src_row + static_cast<size_t>(x) * bytes_per_px;
            const uint8_t b = px[0];
            const uint8_t g = px[1];
            const uint8_t r = px[2];
            dst_row[x] = Color::rgb(r, g, b).value;
        }
    }

    m_img_pixels = decoded;
    m_img_w = w;
    m_img_h = h;

    Serial::write("[BG] Loaded BMP wallpaper ");
    Serial::write(filename);
    Serial::write(" (");
    Serial::write_dec(static_cast<uint32_t>(w));
    Serial::write("x");
    Serial::write_dec(static_cast<uint32_t>(h));
    Serial::write_line(")");

    return true;
}

void BackgroundRenderer::render(Surface& dst) const {
    if (!dst.pixels || dst.width <= 0 || dst.height <= 0) {
        return;
    }
    render_region(dst, dst.bounds());
}

void BackgroundRenderer::render_region(Surface& dst, const Rect& dirty_rect) const {
    const Rect area = dst.clip(dirty_rect);
    if (area.empty()) {
        return;
    }

    switch (m_cfg.mode) {
        case BackgroundMode::Solid:
            render_solid(dst, area);
            break;
        case BackgroundMode::VerticalGradient:
            render_gradient(dst, area);
            break;
        case BackgroundMode::GridPattern:
            render_grid(dst, area);
            break;
        case BackgroundMode::ImageInitrd:
            if (has_image()) {
                render_image(dst, area);
            } else {
                render_grid(dst, area);
            }
            break;
    }
}

void BackgroundRenderer::render_solid(Surface& dst, const Rect& area) const {
    fill_rect(dst, area, m_cfg.primary);
}

void BackgroundRenderer::render_gradient(Surface& dst, const Rect& area) const {
    const int32_t x0 = area.left();
    const int32_t y0 = area.top();
    const int32_t x1 = area.right();
    const int32_t y1 = area.bottom();
    const int32_t total_h = (dst.height > 1) ? (dst.height - 1) : 1;

    if (dst.bpp == 32 && (static_cast<uint32_t>(dst.pitch) % 4u) == 0u) {
        for (int32_t y = y0; y < y1; ++y) {
            const uint32_t row_color = lerp_color_u32(m_cfg.primary, m_cfg.secondary, y, total_h);
            auto* row = reinterpret_cast<uint32_t*>(
                dst.pixels + static_cast<size_t>(y) * static_cast<size_t>(dst.pitch));
            for (int32_t x = x0; x < x1; ++x) {
                row[x] = row_color;
            }
        }
        return;
    }

    for (int32_t y = y0; y < y1; ++y) {
        const Color c{lerp_color_u32(m_cfg.primary, m_cfg.secondary, y, total_h)};
        for (int32_t x = x0; x < x1; ++x) {
            put_pixel(dst, x, y, c);
        }
    }
}

void BackgroundRenderer::render_grid(Surface& dst, const Rect& area) const {
    const int32_t x0 = area.left();
    const int32_t y0 = area.top();
    const int32_t x1 = area.right();
    const int32_t y1 = area.bottom();
    const int32_t total_h = (dst.height > 1) ? (dst.height - 1) : 1;
    const int32_t step = (m_cfg.grid_step > 0) ? m_cfg.grid_step : 32;

    const int32_t origin_x = (dst.width / 2) % step;
    const int32_t origin_y = (dst.height / 2) % step;
    const uint32_t accent_val = m_cfg.accent.value;

    if (dst.bpp == 32 && (static_cast<uint32_t>(dst.pitch) % 4u) == 0u) {
        for (int32_t y = y0; y < y1; ++y) {
            const uint32_t base_color = lerp_color_u32(m_cfg.primary, m_cfg.secondary, y, total_h);
            const bool is_y_line = (((y - origin_y) % step) == 0);
            auto* row = reinterpret_cast<uint32_t*>(
                dst.pixels + static_cast<size_t>(y) * static_cast<size_t>(dst.pitch));

            if (is_y_line) {
                for (int32_t x = x0; x < x1; ++x) {
                    row[x] = accent_val;
                }
            } else {
                for (int32_t x = x0; x < x1; ++x) {
                    const bool is_x_line = (((x - origin_x) % step) == 0);
                    row[x] = is_x_line ? accent_val : base_color;
                }
            }
        }
        return;
    }

    for (int32_t y = y0; y < y1; ++y) {
        const uint32_t base_color = lerp_color_u32(m_cfg.primary, m_cfg.secondary, y, total_h);
        const bool is_y_line = (((y - origin_y) % step) == 0);
        for (int32_t x = x0; x < x1; ++x) {
            const bool is_x_line = (((x - origin_x) % step) == 0);
            put_pixel(dst, x, y, Color{(is_y_line || is_x_line) ? accent_val : base_color});
        }
    }
}

void BackgroundRenderer::render_image(Surface& dst, const Rect& area) const {
    if (!m_img_pixels || m_img_w <= 0 || m_img_h <= 0 || dst.width <= 0 || dst.height <= 0) {
        return;
    }

    const int32_t x0 = area.left();
    const int32_t y0 = area.top();
    const int32_t x1 = area.right();
    const int32_t y1 = area.bottom();

    const uint32_t dst_w_u = static_cast<uint32_t>(dst.width);
    const uint32_t dst_h_u = static_cast<uint32_t>(dst.height);
    const uint32_t img_w_u = static_cast<uint32_t>(m_img_w);
    const uint32_t img_h_u = static_cast<uint32_t>(m_img_h);

    uint32_t crop_x_u = 0u;
    uint32_t crop_y_u = 0u;
    uint32_t crop_w_u = img_w_u;
    uint32_t crop_h_u = img_h_u;

    if (m_cfg.keep_aspect_cover) {
        const uint64_t lhs = static_cast<uint64_t>(img_w_u) * static_cast<uint64_t>(dst_h_u);
        const uint64_t rhs = static_cast<uint64_t>(dst_w_u) * static_cast<uint64_t>(img_h_u);
        if (lhs > rhs) {
            crop_w_u = div64_32(rhs, dst_h_u);
            if (crop_w_u < 1u) crop_w_u = 1u;
            crop_x_u = (img_w_u - crop_w_u) / 2u;
        } else if (lhs < rhs) {
            crop_h_u = div64_32(lhs, dst_w_u);
            if (crop_h_u < 1u) crop_h_u = 1u;
            crop_y_u = (img_h_u - crop_h_u) / 2u;
        }
    }

    if (dst.bpp == 32 && (static_cast<uint32_t>(dst.pitch) % 4u) == 0u) {
        for (int32_t y = y0; y < y1; ++y) {
            const uint32_t sy_off = div64_32(
                static_cast<uint64_t>(static_cast<uint32_t>(y)) * static_cast<uint64_t>(crop_h_u),
                dst_h_u);
            uint32_t sy = crop_y_u + sy_off;
            if (sy >= img_h_u) sy = img_h_u - 1u;

            const uint32_t* img_row = m_img_pixels + static_cast<size_t>(sy) * img_w_u;
            auto* dst_row = reinterpret_cast<uint32_t*>(
                dst.pixels + static_cast<size_t>(y) * static_cast<size_t>(dst.pitch));

            for (int32_t x = x0; x < x1; ++x) {
                const uint32_t sx_off = div64_32(
                    static_cast<uint64_t>(static_cast<uint32_t>(x)) * static_cast<uint64_t>(crop_w_u),
                    dst_w_u);
                uint32_t sx = crop_x_u + sx_off;
                if (sx >= img_w_u) sx = img_w_u - 1u;
                dst_row[x] = img_row[sx];
            }
        }
        return;
    }

    for (int32_t y = y0; y < y1; ++y) {
        const uint32_t sy_off = div64_32(
            static_cast<uint64_t>(static_cast<uint32_t>(y)) * static_cast<uint64_t>(crop_h_u),
            dst_h_u);
        uint32_t sy = crop_y_u + sy_off;
        if (sy >= img_h_u) sy = img_h_u - 1u;
        const uint32_t* img_row = m_img_pixels + static_cast<size_t>(sy) * img_w_u;

        for (int32_t x = x0; x < x1; ++x) {
            const uint32_t sx_off = div64_32(
                static_cast<uint64_t>(static_cast<uint32_t>(x)) * static_cast<uint64_t>(crop_w_u),
                dst_w_u);
            uint32_t sx = crop_x_u + sx_off;
            if (sx >= img_w_u) sx = img_w_u - 1u;
            put_pixel(dst, x, y, Color{img_row[sx]});
        }
    }
}

} // namespace gfx