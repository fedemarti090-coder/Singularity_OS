#pragma once

#include <stdint.h>

namespace cpu
{

    inline uint64_t rdtsc()
    {
        uint32_t lo = 0;
        uint32_t hi = 0;
        asm volatile("rdtsc" : "=a"(lo), "=d"(hi));
        return (static_cast<uint64_t>(hi) << 32) | static_cast<uint64_t>(lo);
    }

    inline uint64_t rdtsc_serialized()
    {
        uint32_t lo = 0;
        uint32_t hi = 0;
        asm volatile(
            "cpuid\n\t"
            "rdtsc"
            : "=a"(lo), "=d"(hi)
            : "a"(0)
            : "ebx", "ecx");
        return (static_cast<uint64_t>(hi) << 32) | static_cast<uint64_t>(lo);
    }

    inline uint32_t delta_cycles32(uint64_t start, uint64_t end)
    {
        if (end <= start)
            return 0;
        const uint64_t diff = end - start;
        return (diff > 0xFFFFFFFFULL) ? 0xFFFFFFFFu : static_cast<uint32_t>(diff);
    }

}