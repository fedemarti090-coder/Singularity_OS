#pragma once

#include <stdint.h>

namespace multiboot
{

    constexpr uint32_t BOOTLOADER_MAGIC = 0x2BADB002;

    constexpr uint32_t INFO_MEM_BASIC = 1u << 0;
    constexpr uint32_t INFO_BOOT_DEV = 1u << 1;
    constexpr uint32_t INFO_CMDLINE = 1u << 2;
    constexpr uint32_t INFO_MODS = 1u << 3;
    constexpr uint32_t INFO_MMAP = 1u << 6;

    constexpr uint32_t MMAP_AVAILABLE = 1u;

    struct __attribute__((packed)) Info
    {
        uint32_t flags;
        uint32_t mem_lower;
        uint32_t mem_upper;
        uint32_t boot_device;
        uint32_t cmdline;
        uint32_t mods_count;
        uint32_t mods_addr;
        uint32_t syms[4];
        uint32_t mmap_length;
        uint32_t mmap_addr;
    };

    struct __attribute__((packed)) MmapEntry
    {
        uint32_t size;
        uint64_t addr;
        uint64_t len;
        uint32_t type;
    };

    struct __attribute__((packed)) Module
    {
        uint32_t mod_start;
        uint32_t mod_end;
        uint32_t cmdline;
        uint32_t pad;
    };

}