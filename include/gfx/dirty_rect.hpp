#pragma once

#include <stddef.h>
#include <stdint.h>
#include "types.hpp"
#include "primitives.hpp"

namespace gfx
{

    class Backbuffer;

    class DirtyRectList
    {
    public:
        static constexpr size_t kMaxRects = 64u;

        DirtyRectList() = default;

        void clear();
        bool empty() const { return m_count == 0u; }
        size_t count() const { return m_count; }
        bool full_redraw() const { return m_full_redraw; }

        void mark_full();
        void invalidate(const Rect &r, int32_t bounds_w, int32_t bounds_h);
        void invalidate_moved(const Rect &old_r, const Rect &new_r, int32_t bounds_w, int32_t bounds_h);

        const Rect &at(size_t index) const { return m_rects[index]; }
        const Rect *data() const { return m_rects; }

    private:
        Rect m_rects[kMaxRects]{};
        size_t m_count = 0u;
        bool m_full_redraw = false;

        static Rect union_rect(const Rect &a, const Rect &b);
        static bool should_merge(const Rect &a, const Rect &b);
        void insert_merged(const Rect &r);
        void coalesce_overflow(const Rect &incoming);
    };

    void present_dirty(Surface& dst_fb, Backbuffer& bb, DirtyRectList& dirty);

}