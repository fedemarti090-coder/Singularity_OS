#pragma once

#include <stddef.h>
#include <stdint.h>

namespace heap
{

    void init(uint32_t start_virt_addr, size_t size_bytes);

    void *alloc(size_t size, size_t align = 16);
    void free(void *ptr);

    size_t total_bytes();
    size_t used_bytes();
    size_t free_bytes();

}

void *operator new(size_t size);
void *operator new[](size_t size);
void *operator new(size_t size, size_t align);
void *operator new[](size_t size, size_t align);

void operator delete(void *ptr) noexcept;
void operator delete[](void *ptr) noexcept;
void operator delete(void *ptr, size_t size) noexcept;
void operator delete[](void *ptr, size_t size) noexcept;