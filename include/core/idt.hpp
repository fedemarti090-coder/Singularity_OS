#pragma once

#include <stdint.h>

struct CpuRegisters
{
    uint32_t ds;
    uint32_t edi, esi, ebp, esp_dummy, ebx, edx, ecx, eax;
    uint32_t int_no;
    uint32_t err_code;
    uint32_t eip, cs, eflags, useresp, ss;
};

namespace idt
{

    using InterruptHandler = void (*)(CpuRegisters *regs);

    void init();
    void register_handler(uint8_t vector, InterruptHandler handler);
    [[noreturn]] void panic(const char *reason, const CpuRegisters *regs = nullptr);

    void register_gate(uint8_t vector, uint32_t stub_addr);

}