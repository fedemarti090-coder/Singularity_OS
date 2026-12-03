#pragma once

#include <stdint.h>

namespace timer
{

    void init(uint32_t frequency_hz = 1000);
    uint32_t frequency();
    uint64_t ticks();
    uint64_t milliseconds();
    void sleep_ticks(uint64_t delta_ticks);
    void sleep_ms(uint64_t ms);

}