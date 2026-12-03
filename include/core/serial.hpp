#pragma once

#include <stddef.h>
#include <stdint.h>

class Serial {
public:
    static constexpr uint16_t COM1 = 0x3F8;

    static void init(uint16_t port = COM1);
    static bool is_ready(uint16_t port = COM1);

    static void putc(char c, uint16_t port = COM1);
    static void write(const char* str, uint16_t port = COM1);
    static void write_line(const char* str, uint16_t port = COM1);
    static void write_hex(uint32_t value, bool prefix = true, uint16_t port = COM1);
    static void write_dec(uint32_t value, uint16_t port = COM1);
};