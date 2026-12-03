#pragma once

#include <stddef.h>
#include <stdint.h>

namespace pmm
{

    constexpr uint32_t PAGE_SIZE = 4096u;
    constexpr uint32_t INVALID_FRAME = 0xFFFFFFFFu;

    void init(uint32_t mb_addr, uint32_t kernel_start_phys, uint32_t kernel_end_phys);

    uint32_t alloc_frame();
    void free_frame(uint32_t frame_phys_addr);

    void mark_region_used(uint32_t start_addr, uint32_t end_addr);
    void mark_region_free(uint32_t start_addr, uint32_t end_addr);

    uint32_t total_frames();
    uint32_t used_frames();
    uint32_t free_frames();
    uint32_t highest_managed_addr();

}