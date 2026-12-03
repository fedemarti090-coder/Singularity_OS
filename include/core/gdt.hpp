#pragma once

#include <stdint.h>

namespace gdt
{

    constexpr uint16_t KERNEL_CODE_SEL = 0x08;
    constexpr uint16_t KERNEL_DATA_SEL = 0x10;
    constexpr uint16_t USER_CODE_SEL = 0x18;
    constexpr uint16_t USER_DATA_SEL = 0x20;

    void init();

}