#include "paging.hpp"
#include "pmm.hpp"
#include "memory.hpp"
#include "serial.hpp"

namespace
{

    constexpr uint32_t ENTRIES_PER_TABLE = 1024u;
    constexpr uint32_t ADDR_MASK = 0xFFFFF000u;

    alignas(4096) uint32_t g_page_directory[ENTRIES_PER_TABLE];

    // Pool statico Page Table (256 tabelle = 1 GB mappabile, 1 MB in .bss)
    constexpr uint32_t MAX_PAGE_TABLES = 256u;
    alignas(4096) uint32_t g_page_tables[MAX_PAGE_TABLES][ENTRIES_PER_TABLE];
    uint32_t g_used_page_tables = 0;

    inline void invlpg(uint32_t virt_addr)
    {
        asm volatile("invlpg (%0)" : : "r"(virt_addr) : "memory");
    }

    uint32_t *alloc_page_table_entry(uint32_t pd_index, uint32_t flags)
    {
        if (g_used_page_tables >= MAX_PAGE_TABLES)
        {
            return nullptr;
        }
        uint32_t *pt = g_page_tables[g_used_page_tables++];
        memset(pt, 0, sizeof(uint32_t) * ENTRIES_PER_TABLE);

        const uint32_t pt_phys = reinterpret_cast<uint32_t>(pt);
        g_page_directory[pd_index] = (pt_phys & ADDR_MASK) | (flags & 0xFFFu) | paging::PAGE_PRESENT;
        return pt;
    }

}

namespace paging
{

    void init(uint32_t map_bytes)
    {
        memset(g_page_directory, 0, sizeof(g_page_directory));
        g_used_page_tables = 0;

        if (map_bytes < 16u * 1024u * 1024u)
        {
            map_bytes = 16u * 1024u * 1024u;
        }
        if (map_bytes > MAX_PAGE_TABLES * 4u * 1024u * 1024u)
        {
            map_bytes = MAX_PAGE_TABLES * 4u * 1024u * 1024u;
        }

        const uint32_t aligned_bytes = (map_bytes + (4u * 1024u * 1024u) - 1u) & ~((4u * 1024u * 1024u) - 1u);
        const uint32_t num_pages = aligned_bytes / pmm::PAGE_SIZE;

        Serial::write_line("[PAGING] map loop start");
        for (uint32_t p = 0; p < num_pages; ++p)
        {
            const uint32_t addr = p * pmm::PAGE_SIZE;
            map_page(addr, addr, PAGE_PRESENT | PAGE_RW);
        }

        const uint32_t pd_start = reinterpret_cast<uint32_t>(&g_page_directory[0]);
        const uint32_t pd_end = pd_start + sizeof(g_page_directory);
        pmm::mark_region_used(pd_start, pd_end);

        if (g_used_page_tables > 0)
        {
            const uint32_t pt_start = reinterpret_cast<uint32_t>(&g_page_tables[0][0]);
            const uint32_t pt_end = pt_start + (g_used_page_tables * sizeof(g_page_tables[0]));
            pmm::mark_region_used(pt_start, pt_end);
        }

        Serial::write_line("[PAGING] before CR3");
        uint32_t cr3_val = reinterpret_cast<uint32_t>(&g_page_directory[0]);
        uint32_t cr0_val = 0;
        asm volatile(
            "mov %0, %%cr3\n\t"
            "mov %%cr0, %1\n\t"
            "or $0x80000000, %1\n\t"
            "mov %1, %%cr0"
            : "=r"(cr0_val)
            : "r"(cr3_val)
            : "memory");

        Serial::write("[PAGING] Enabled with identity map: ");
        Serial::write_dec(aligned_bytes / (1024u * 1024u));
        Serial::write(" MB | PTs: ");
        Serial::write_dec(g_used_page_tables);
        Serial::putc('\n');
    }

    bool map_page(uint32_t virt_addr, uint32_t phys_addr, uint32_t flags)
    {
        const uint32_t pd_index = (virt_addr >> 22) & 0x3FFu;
        const uint32_t pt_index = (virt_addr >> 12) & 0x3FFu;

        uint32_t *pt = nullptr;
        if ((g_page_directory[pd_index] & PAGE_PRESENT) == 0)
        {
            pt = alloc_page_table_entry(pd_index, flags);
            if (!pt)
            {
                return false;
            }
        }
        else
        {
            const uint32_t pt_phys = g_page_directory[pd_index] & ADDR_MASK;
            pt = reinterpret_cast<uint32_t *>(pt_phys);
        }

        pt[pt_index] = (phys_addr & ADDR_MASK) | (flags & 0xFFFu);
        invlpg(virt_addr);
        return true;
    }

    uint32_t get_phys_addr(uint32_t virt_addr)
    {
        const uint32_t pd_index = (virt_addr >> 22) & 0x3FFu;
        const uint32_t pt_index = (virt_addr >> 12) & 0x3FFu;

        if ((g_page_directory[pd_index] & PAGE_PRESENT) == 0)
        {
            return 0;
        }
        const uint32_t *pt = reinterpret_cast<const uint32_t *>(g_page_directory[pd_index] & ADDR_MASK);
        if ((pt[pt_index] & PAGE_PRESENT) == 0)
        {
            return 0;
        }
        return (pt[pt_index] & ADDR_MASK) | (virt_addr & 0xFFFu);
    }

    uint32_t page_directory_phys()
    {
        return reinterpret_cast<uint32_t>(&g_page_directory[0]);
    }

}

