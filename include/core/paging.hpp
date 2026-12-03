#pragma once

#include <stdint.h>

namespace paging
{

    constexpr uint32_t PAGE_PRESENT = 1u << 0;
    constexpr uint32_t PAGE_RW = 1u << 1;
    constexpr uint32_t PAGE_USER = 1u << 2;
    constexpr uint32_t PAGE_PWT = 1u << 3;
    constexpr uint32_t PAGE_PCD = 1u << 4;

    void init(uint32_t map_bytes = 128u * 1024u * 1024u);
    bool map_page(uint32_t virt_addr, uint32_t phys_addr, uint32_t flags = PAGE_PRESENT | PAGE_RW);
    uint32_t get_phys_addr(uint32_t virt_addr);
    uint32_t page_directory_phys();

}