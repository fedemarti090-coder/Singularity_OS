#include "heap.hpp"
#include "memory.hpp"
#include "serial.hpp"

namespace
{

    constexpr uint32_t BLOCK_MAGIC = 0x53484550u;   // 'SHEP'
    constexpr uint32_t BACKREF_MAGIC = 0x53425246u; // 'SBRF'
    constexpr size_t MIN_ALIGN = 16u;

    struct BlockHeader
    {
        uint32_t magic;
        size_t size;
        bool free;
        BlockHeader *next;
        BlockHeader *prev;
    };

    struct BackRef
    {
        uint32_t magic;
        BlockHeader *owner;
    };

    BlockHeader *g_head = nullptr;
    size_t g_total_size = 0;
    size_t g_used_payload = 0;

    inline size_t align_up(size_t val, size_t align)
    {
        if (align < MIN_ALIGN)
            align = MIN_ALIGN;
        const size_t mask = align - 1u;
        return (val + mask) & ~mask;
    }

    void split_block(BlockHeader *blk, size_t req_size)
    {
        const size_t aligned_req = align_up(req_size, MIN_ALIGN);
        const size_t min_split_extra = sizeof(BlockHeader) + MIN_ALIGN;

        if (blk->size <= aligned_req + min_split_extra)
        {
            return;
        }

        uint8_t *raw = reinterpret_cast<uint8_t *>(blk + 1);
        auto *new_blk = reinterpret_cast<BlockHeader *>(raw + aligned_req);

        new_blk->magic = BLOCK_MAGIC;
        new_blk->size = blk->size - aligned_req - sizeof(BlockHeader);
        new_blk->free = true;
        new_blk->next = blk->next;
        new_blk->prev = blk;

        if (new_blk->next)
        {
            new_blk->next->prev = new_blk;
        }

        blk->size = aligned_req;
        blk->next = new_blk;
    }

    void coalesce(BlockHeader *blk)
    {
        if (!blk)
            return;

        if (blk->next && blk->next->free && blk->next->magic == BLOCK_MAGIC)
        {
            BlockHeader *nxt = blk->next;
            blk->size += sizeof(BlockHeader) + nxt->size;
            blk->next = nxt->next;
            if (blk->next)
            {
                blk->next->prev = blk;
            }
            nxt->magic = 0;
        }

        if (blk->prev && blk->prev->free && blk->prev->magic == BLOCK_MAGIC)
        {
            BlockHeader *prv = blk->prev;
            prv->size += sizeof(BlockHeader) + blk->size;
            prv->next = blk->next;
            if (prv->next)
            {
                prv->next->prev = prv;
            }
            blk->magic = 0;
        }
    }

} 

namespace heap
{

    void init(uint32_t start_virt_addr, size_t size_bytes)
    {
        g_head = nullptr;
        g_total_size = 0;
        g_used_payload = 0;

        if (size_bytes <= sizeof(BlockHeader) + MIN_ALIGN)
        {
            Serial::write_line("[HEAP] ERROR: Heap region too small");
            return;
        }

        const uintptr_t aligned_start = align_up(static_cast<uintptr_t>(start_virt_addr), MIN_ALIGN);
        const uintptr_t end_addr = static_cast<uintptr_t>(start_virt_addr) + size_bytes;
        if (end_addr <= aligned_start + sizeof(BlockHeader) + MIN_ALIGN)
        {
            Serial::write_line("[HEAP] ERROR: Aligned heap region too small");
            return;
        }

        g_head = reinterpret_cast<BlockHeader *>(aligned_start);
        g_head->magic = BLOCK_MAGIC;
        g_head->size = (end_addr - aligned_start) - sizeof(BlockHeader);
        g_head->free = true;
        g_head->next = nullptr;
        g_head->prev = nullptr;

        g_total_size = g_head->size;

        Serial::write("[HEAP] Initialized at ");
        Serial::write_hex(static_cast<uint32_t>(aligned_start));
        Serial::write(" | Payload capacity: ");
        Serial::write_dec(static_cast<uint32_t>(g_total_size / 1024u));
        Serial::write_line(" KB");
    }

    void *alloc(size_t size, size_t align)
    {
        if (!g_head || size == 0)
        {
            return nullptr;
        }

        const size_t req_align = (align < MIN_ALIGN) ? MIN_ALIGN : align;
        const size_t req_size = align_up(size, MIN_ALIGN);

        for (BlockHeader *cur = g_head; cur != nullptr; cur = cur->next)
        {
            if (cur->magic != BLOCK_MAGIC)
            {
                Serial::write_line("[HEAP] CORRUPTION detected in heap list!");
                return nullptr;
            }

            if (!cur->free)
            {
                continue;
            }

            uint8_t *payload_start = reinterpret_cast<uint8_t *>(cur + 1);
            uintptr_t p_addr = reinterpret_cast<uintptr_t>(payload_start);
            uintptr_t aligned_p = (p_addr + req_align - 1u) & ~(req_align - 1u);

            size_t pad = static_cast<size_t>(aligned_p - p_addr);
            if (pad > 0 && pad < sizeof(BackRef))
            {
                aligned_p += req_align;
                pad = static_cast<size_t>(aligned_p - p_addr);
            }

            const size_t needed = pad + req_size;
            if (cur->size < needed)
            {
                continue;
            }

            const size_t remaining_after = cur->size - needed;
            if (remaining_after > sizeof(BlockHeader) + MIN_ALIGN)
            {
                auto *rem_blk = reinterpret_cast<BlockHeader *>(aligned_p + req_size);
                rem_blk->magic = BLOCK_MAGIC;
                rem_blk->size = remaining_after - sizeof(BlockHeader);
                rem_blk->free = true;
                rem_blk->next = cur->next;
                rem_blk->prev = cur;
                if (rem_blk->next)
                {
                    rem_blk->next->prev = rem_blk;
                }
                cur->next = rem_blk;
                cur->size = needed;
            }

            if (pad >= sizeof(BackRef))
            {
                auto *br = reinterpret_cast<BackRef *>(aligned_p - sizeof(BackRef));
                br->magic = BACKREF_MAGIC;
                br->owner = cur;
            }

            cur->free = false;
            g_used_payload += cur->size;
            return reinterpret_cast<void *>(aligned_p);
        }

        return nullptr;
    }

    void free(void *ptr)
    {
        if (!ptr || !g_head)
        {
            return;
        }

        uintptr_t addr = reinterpret_cast<uintptr_t>(ptr);
        BlockHeader *blk = nullptr;

        if (addr >= sizeof(BackRef))
        {
            auto *br = reinterpret_cast<BackRef *>(addr - sizeof(BackRef));
            if (br->magic == BACKREF_MAGIC && br->owner && br->owner->magic == BLOCK_MAGIC)
            {
                blk = br->owner;
                br->magic = 0;
            }
        }

        if (!blk)
        {
            blk = reinterpret_cast<BlockHeader *>(static_cast<uint8_t *>(ptr) - sizeof(BlockHeader));
        }

        if (blk->magic != BLOCK_MAGIC || blk->free)
        {
            return;
        }

        blk->free = true;
        if (g_used_payload >= blk->size)
        {
            g_used_payload -= blk->size;
        }
        else
        {
            g_used_payload = 0;
        }

        coalesce(blk);
    }

    size_t total_bytes()
    {
        return g_total_size;
    }

    size_t used_bytes()
    {
        return g_used_payload;
    }

    size_t free_bytes()
    {
        return (g_total_size > g_used_payload) ? (g_total_size - g_used_payload) : 0u;
    }

}

void *operator new(size_t size)
{
    return heap::alloc(size);
}

void *operator new[](size_t size)
{
    return heap::alloc(size);
}

void *operator new(size_t size, size_t align)
{
    return heap::alloc(size, align);
}

void *operator new[](size_t size, size_t align)
{
    return heap::alloc(size, align);
}

void operator delete(void *ptr) noexcept
{
    heap::free(ptr);
}

void operator delete[](void *ptr) noexcept
{
    heap::free(ptr);
}

void operator delete(void *ptr, size_t) noexcept
{
    heap::free(ptr);
}

void operator delete[](void *ptr, size_t) noexcept
{
    heap::free(ptr);
}