#pragma once

#include <stdint.h>
#include "idt.hpp"

namespace pic
{

    constexpr uint8_t IRQ_BASE = 32;

    void init();
    void send_eoi(uint8_t irq);
    void mask_irq(uint8_t irq);
    void unmask_irq(uint8_t irq);
    void disable_all();
    void register_irq(uint8_t irq, idt::InterruptHandler handler);

}