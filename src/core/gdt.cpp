#include "gdt.hpp"

namespace
{

    struct __attribute__((packed)) GdtEntry
    {
        uint16_t limit_low;
        uint16_t base_low;
        uint8_t base_mid;
        uint8_t access;
        uint8_t granularity;
        uint8_t base_high;
    };

    struct __attribute__((packed)) GdtPtr
    {
        uint16_t limit;
        uint32_t base;
    };

    constexpr int GDT_ENTRIES = 5;

    alignas(8) GdtEntry g_gdt[GDT_ENTRIES];
    GdtPtr g_gdt_ptr;

    void set_entry(int idx, uint32_t base, uint32_t limit, uint8_t access, uint8_t gran_flags)
    {
        g_gdt[idx].base_low = static_cast<uint16_t>(base & 0xFFFF);
        g_gdt[idx].base_mid = static_cast<uint8_t>((base >> 16) & 0xFF);
        g_gdt[idx].base_high = static_cast<uint8_t>((base >> 24) & 0xFF);
        g_gdt[idx].limit_low = static_cast<uint16_t>(limit & 0xFFFF);
        g_gdt[idx].access = access;
        g_gdt[idx].granularity = static_cast<uint8_t>(((limit >> 16) & 0x0F) | (gran_flags & 0xF0));
    }

}

extern "C" void gdt_flush(uint32_t gdt_ptr_addr);

namespace gdt
{

    void init()
    {
        // 0x00: Null descriptor
        set_entry(0, 0, 0, 0x00, 0x00);
        // 0x08: Kernel code (Ring 0, executable, readable, 32-bit, 4KB granularity)
        set_entry(1, 0, 0xFFFFF, 0x9A, 0xCF);
        // 0x10: Kernel data (Ring 0, read/write, 32-bit, 4KB granularity)
        set_entry(2, 0, 0xFFFFF, 0x92, 0xCF);
        // 0x18: User code (Ring 3, executable, readable, 32-bit, 4KB granularity)
        set_entry(3, 0, 0xFFFFF, 0xFA, 0xCF);
        // 0x20: User data (Ring 3, read/write, 32-bit, 4KB granularity)
        set_entry(4, 0, 0xFFFFF, 0xF2, 0xCF);

        g_gdt_ptr.limit = static_cast<uint16_t>(sizeof(g_gdt) - 1);
        g_gdt_ptr.base = reinterpret_cast<uint32_t>(&g_gdt[0]);

        gdt_flush(reinterpret_cast<uint32_t>(&g_gdt_ptr));
    }

}