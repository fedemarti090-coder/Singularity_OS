#pragma once

#include <stddef.h>
#include <stdint.h>
#include "types.hpp"
#include "primitives.hpp"

namespace gfx
{

    enum class BackgroundMode : uint8_t
    {
        Solid = 0,
        VerticalGradient,
        GridPattern,
        ImageInitrd
    };

    struct BackgroundConfig
    {
        BackgroundMode mode = BackgroundMode::GridPattern;
        Color primary = Color::rgb(0x0B, 0x0E, 0x14);
        Color secondary = Color::rgb(0x16, 0x1D, 0x2B);
        Color accent = Color::rgb(0x23, 0x2E, 0x42);
        int32_t grid_step = 32;
        const char *image_name = "wallpaper.bmp";
        bool keep_aspect_cover = true;
    };

    class BackgroundRenderer
    {
    public:
        BackgroundRenderer() = default;
        ~BackgroundRenderer();

        BackgroundRenderer(const BackgroundRenderer &) = delete;
        BackgroundRenderer &operator=(const BackgroundRenderer &) = delete;

        void configure(const BackgroundConfig &cfg);
        const BackgroundConfig &config() const;

        bool load_bmp_from_initrd(const char *filename);
        void unload_image();
        bool has_image() const;

        void render(Surface &dst) const;
        void render_region(Surface &dst, const Rect &dirty_rect) const;

    private:
        BackgroundConfig m_cfg{};
        uint32_t *m_img_pixels = nullptr;
        int32_t m_img_w = 0;
        int32_t m_img_h = 0;

        void render_solid(Surface &dst, const Rect &area) const;
        void render_gradient(Surface &dst, const Rect &area) const;
        void render_grid(Surface &dst, const Rect &area) const;
        void render_image(Surface &dst, const Rect &area) const;
    };

}