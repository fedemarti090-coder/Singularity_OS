#include "pmm.hpp"
#include "multiboot.hpp"
#include "memory.hpp"
#include "serial.hpp"

namespace
{

    // 512 MB di spazio fisico tracciabile (131072 frame * 4 KB)
    constexpr uint32_t MAX_MANAGED_BYTES = 512u * 1024u * 1024u;
    constexpr uint32_t MAX_FRAMES = MAX_MANAGED_BYTES / pmm::PAGE_SIZE;
    constexpr uint32_t BITMAP_WORDS = MAX_FRAMES / 32u;

    alignas(64) uint32_t g_bitmap[BITMAP_WORDS];
    uint32_t g_total_frames = 0;
    uint32_t g_used_frames = 0;
    uint32_t g_highest_addr = 0;

    inline uint32_t addr_to_frame(uint32_t addr)
    {
        return addr / pmm::PAGE_SIZE;
    }

    inline uint32_t frame_to_addr(uint32_t frame)
    {
        return frame * pmm::PAGE_SIZE;
    }

    inline bool test_bit(uint32_t frame)
    {
        return ((g_bitmap[frame >> 5] >> (frame & 31u)) & 1u) != 0;
    }

    inline void set_bit(uint32_t frame)
    {
        const uint32_t idx = frame >> 5;
        const uint32_t mask = 1u << (frame & 31u);
        if ((g_bitmap[idx] & mask) == 0)
        {
            g_bitmap[idx] |= mask;
            ++g_used_frames;
        }
    }

    inline void clear_bit(uint32_t frame)
    {
        const uint32_t idx = frame >> 5;
        const uint32_t mask = 1u << (frame & 31u);
        if ((g_bitmap[idx] & mask) != 0)
        {
            g_bitmap[idx] &= ~mask;
            if (g_used_frames > 0)
            {
                --g_used_frames;
            }
        }
    }

}

namespace pmm
{

    void init(uint32_t mb_addr, uint32_t kernel_start_phys, uint32_t kernel_end_phys)
    {
        memset(g_bitmap, 0xFF, sizeof(g_bitmap));
        g_total_frames = 0;
        g_used_frames = MAX_FRAMES;
        g_highest_addr = 0;

        const auto *mb = reinterpret_cast<const multiboot::Info *>(mb_addr);
        if (!mb || (mb->flags & multiboot::INFO_MMAP) == 0 || mb->mmap_length == 0)
        {
            Serial::write_line("[PMM] WARNING: No Multiboot mmap found, fallback to 16MB");
            mark_region_free(0x00000000u, 16u * 1024u * 1024u);
            g_total_frames = (16u * 1024u * 1024u) / PAGE_SIZE;
            g_highest_addr = 16u * 1024u * 1024u;
            mark_region_used(0x00000000u, 0x00100000u);
            mark_region_used(kernel_start_phys, kernel_end_phys);
            return;
        }

        uint32_t highest_end = 0;
        uint32_t available_frames = 0;

        uintptr_t cur = mb->mmap_addr;
        const uintptr_t end = mb->mmap_addr + mb->mmap_length;

        while (cur < end)
        {
            const auto *entry = reinterpret_cast<const multiboot::MmapEntry *>(cur);

            if (entry->type == multiboot::MMAP_AVAILABLE && entry->len > 0)
            {
                if (entry->addr < MAX_MANAGED_BYTES)
                {
                    uint64_t region_start = entry->addr;
                    uint64_t region_end = entry->addr + entry->len;

                    if (region_end > MAX_MANAGED_BYTES)
                    {
                        region_end = MAX_MANAGED_BYTES;
                    }

                    const uint32_t aligned_start = static_cast<uint32_t>((region_start + PAGE_SIZE - 1u) & ~(PAGE_SIZE - 1u));
                    const uint32_t aligned_end = static_cast<uint32_t>(region_end & ~static_cast<uint64_t>(PAGE_SIZE - 1u));

                    if (aligned_end > aligned_start)
                    {
                        mark_region_free(aligned_start, aligned_end);
                        available_frames += (aligned_end - aligned_start) / PAGE_SIZE;
                        if (aligned_end > highest_end)
                        {
                            highest_end = aligned_end;
                        }
                    }
                }
            }

            cur += entry->size + sizeof(entry->size);
        }

        g_total_frames = available_frames;
        g_highest_addr = highest_end;

        // primo 1 MB riservato (BIOS, IVT, BDA, VGA) && immagine kernel
        mark_region_used(0x00000000u, 0x00100000u);
        mark_region_used(kernel_start_phys, kernel_end_phys);

        Serial::write("[PMM] Total RAM frames: ");
        Serial::write_dec(g_total_frames);
        Serial::write(" | Free frames: ");
        Serial::write_dec(free_frames());
        Serial::write(" | Highest phys: ");
        Serial::write_hex(g_highest_addr);
        Serial::putc('\n');
    }

    void mark_region_used(uint32_t start_addr, uint32_t end_addr)
    {
        if (end_addr <= start_addr)
            return;
        const uint32_t s = start_addr & ~(PAGE_SIZE - 1u);
        const uint32_t e = (end_addr + PAGE_SIZE - 1u) & ~(PAGE_SIZE - 1u);

        uint32_t f_start = addr_to_frame(s);
        uint32_t f_end = addr_to_frame(e);
        if (f_end > MAX_FRAMES)
            f_end = MAX_FRAMES;

        for (uint32_t f = f_start; f < f_end; ++f)
        {
            set_bit(f);
        }
    }

    void mark_region_free(uint32_t start_addr, uint32_t end_addr)
    {
        if (end_addr <= start_addr)
            return;
        const uint32_t s = (start_addr + PAGE_SIZE - 1u) & ~(PAGE_SIZE - 1u);
        const uint32_t e = end_addr & ~(PAGE_SIZE - 1u);

        uint32_t f_start = addr_to_frame(s);
        uint32_t f_end = addr_to_frame(e);
        if (f_end > MAX_FRAMES)
            f_end = MAX_FRAMES;

        for (uint32_t f = f_start; f < f_end; ++f)
        {
            clear_bit(f);
        }
    }

    uint32_t alloc_frame()
    {
        for (uint32_t word = 0; word < BITMAP_WORDS; ++word)
        {
            if (g_bitmap[word] != 0xFFFFFFFFu)
            {
                for (uint32_t bit = 0; bit < 32u; ++bit)
                {
                    const uint32_t frame = (word << 5) | bit;
                    if (frame >= MAX_FRAMES)
                    {
                        return INVALID_FRAME;
                    }
                    if (!test_bit(frame))
                    {
                        set_bit(frame);
                        return frame_to_addr(frame);
                    }
                }
            }
        }
        return INVALID_FRAME;
    }

    void free_frame(uint32_t frame_phys_addr)
    {
        const uint32_t frame = addr_to_frame(frame_phys_addr & ~(PAGE_SIZE - 1u));
        if (frame < MAX_FRAMES)
        {
            clear_bit(frame);
        }
    }

    uint32_t total_frames()
    {
        return g_total_frames;
    }

    uint32_t used_frames()
    {
        return g_used_frames;
    }

    uint32_t free_frames()
    {
        const uint32_t managed_free = (MAX_FRAMES > g_used_frames) ? (MAX_FRAMES - g_used_frames) : 0u;
        return (managed_free < g_total_frames) ? managed_free : g_total_frames;
    }

    uint32_t highest_managed_addr()
    {
        return g_highest_addr;
    }

}