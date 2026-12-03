#include "dirty_rect.hpp"
#include "backbuffer.hpp"

namespace
{

    inline int32_t min_i32(int32_t a, int32_t b)
    {
        return (a < b) ? a : b;
    }

    inline int32_t max_i32(int32_t a, int32_t b)
    {
        return (a > b) ? a : b;
    }

    inline gfx::Rect clip_to_bounds(const gfx::Rect &r, int32_t w, int32_t h)
    {
        if (r.empty() || w <= 0 || h <= 0)
        {
            return gfx::Rect{0, 0, 0, 0};
        }
        const int32_t x0 = max_i32(r.left(), 0);
        const int32_t y0 = max_i32(r.top(), 0);
        const int32_t x1 = min_i32(r.right(), w);
        const int32_t y1 = min_i32(r.bottom(), h);
        if (x1 <= x0 || y1 <= y0)
        {
            return gfx::Rect{0, 0, 0, 0};
        }
        return gfx::Rect{x0, y0, x1 - x0, y1 - y0};
    }

}

namespace gfx
{

    void DirtyRectList::clear()
    {
        m_count = 0u;
        m_full_redraw = false;
    }

    void DirtyRectList::mark_full()
    {
        m_count = 0u;
        m_full_redraw = true;
    }

    Rect DirtyRectList::union_rect(const Rect &a, const Rect &b)
    {
        if (a.empty())
            return b;
        if (b.empty())
            return a;
        const int32_t x0 = min_i32(a.left(), b.left());
        const int32_t y0 = min_i32(a.top(), b.top());
        const int32_t x1 = max_i32(a.right(), b.right());
        const int32_t y1 = max_i32(a.bottom(), b.bottom());
        return Rect{x0, y0, x1 - x0, y1 - y0};
    }

    bool DirtyRectList::should_merge(const Rect &a, const Rect &b)
    {
        if (a.empty() || b.empty())
            return false;

        const bool overlap_x = (a.left() <= b.right() + 1) && (b.left() <= a.right() + 1);
        const bool overlap_y = (a.top() <= b.bottom() + 1) && (b.top() <= a.bottom() + 1);
        return overlap_x && overlap_y;
    }

    void DirtyRectList::insert_merged(const Rect &r)
    {
        Rect cur = r;
        bool merged_any = true;

        while (merged_any)
        {
            merged_any = false;
            for (size_t i = 0u; i < m_count; ++i)
            {
                if (should_merge(m_rects[i], cur))
                {
                    cur = union_rect(m_rects[i], cur);
                    for (size_t j = i; j + 1u < m_count; ++j)
                    {
                        m_rects[j] = m_rects[j + 1u];
                    }
                    --m_count;
                    merged_any = true;
                    break;
                }
            }
        }

        if (m_count < kMaxRects)
        {
            m_rects[m_count++] = cur;
        }
        else
        {
            coalesce_overflow(cur);
        }
    }

    void DirtyRectList::coalesce_overflow(const Rect &incoming)
    {
        size_t best_idx = 0u;
        int64_t best_cost = 0x7FFFFFFFFFFFFFFFll;

        for (size_t i = 0u; i < m_count; ++i)
        {
            const Rect u = union_rect(m_rects[i], incoming);
            const int64_t area = static_cast<int64_t>(u.w) * static_cast<int64_t>(u.h);
            if (area < best_cost)
            {
                best_cost = area;
                best_idx = i;
            }
        }

        m_rects[best_idx] = union_rect(m_rects[best_idx], incoming);
    }

    void DirtyRectList::invalidate(const Rect &r, int32_t bounds_w, int32_t bounds_h)
    {
        if (m_full_redraw)
        {
            return;
        }
        const Rect clipped = clip_to_bounds(r, bounds_w, bounds_h);
        if (clipped.empty())
        {
            return;
        }
        insert_merged(clipped);
    }

    void DirtyRectList::invalidate_moved(const Rect &old_r,
                                         const Rect &new_r,
                                         int32_t bounds_w,
                                         int32_t bounds_h)
    {
        if (m_full_redraw)
        {
            return;
        }
        invalidate(old_r, bounds_w, bounds_h);
        invalidate(new_r, bounds_w, bounds_h);
    }

    void present_dirty(Surface &dst_fb, Backbuffer &bb, DirtyRectList &dirty)
    {
        if (dirty.full_redraw())
        {
            bb.present(dst_fb);
            dirty.clear();
            return;
        }

        for (size_t i = 0u; i < dirty.count(); ++i)
        {
            bb.present_rect(dst_fb, dirty.at(i));
        }
        dirty.clear();
    }

}