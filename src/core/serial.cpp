#include "serial.hpp"
#include "io.hpp"

namespace
{

    constexpr uint16_t REG_DATA = 0;   // THR / RBR (quando DLAB = 0)
    constexpr uint16_t REG_IER = 1;    // Interrupt Enable (quando DLAB = 0)
    constexpr uint16_t REG_DIV_LO = 0; // Divisor Low (quando DLAB = 1)
    constexpr uint16_t REG_DIV_HI = 1; // Divisor High (quando DLAB = 1)
    constexpr uint16_t REG_FCR = 2;    // FIFO Control
    constexpr uint16_t REG_LCR = 3;    // Line Control
    constexpr uint16_t REG_MCR = 4;    // Modem Control
    constexpr uint16_t REG_LSR = 5;    // Line Status

    constexpr uint8_t LCR_8N1 = 0x03;
    constexpr uint8_t LCR_DLAB = 0x80;
    constexpr uint8_t FCR_FIFO_ENABLE = 0xC7;  // Enable FIFO, clear RX/TX, 14-byte threshold
    constexpr uint8_t MCR_DTR_RTS_OUT2 = 0x0B; // DTR + RTS + OUT2
    constexpr uint8_t MCR_LOOPBACK = 0x10;
    constexpr uint8_t LSR_TX_EMPTY = 0x20;
    constexpr uint8_t LSR_DATA_READY = 0x01;

} // namespace

void Serial::init(uint16_t port)
{
    io::outb(port + REG_IER, 0x00);     // Disabilita interrupt UART
    io::outb(port + REG_LCR, LCR_DLAB); // Abilita DLAB per impostare baud rate
    io::outb(port + REG_DIV_LO, 0x01);  // 115200 baud (115200 / 1)
    io::outb(port + REG_DIV_HI, 0x00);
    io::outb(port + REG_LCR, LCR_8N1); // 8 bit, no parity, 1 stop bit (DLAB = 0)
    io::outb(port + REG_FCR, FCR_FIFO_ENABLE);
    io::outb(port + REG_MCR, MCR_LOOPBACK);

    io::outb(port + REG_DATA, 0xAE);
    for (int i = 0; i < 10000; ++i)
    {
        if (io::inb(port + REG_LSR) & LSR_DATA_READY)
        {
            (void)io::inb(port + REG_DATA);
            break;
        }
    }

    // Modalità operativa normale
    io::outb(port + REG_MCR, MCR_DTR_RTS_OUT2);
}

bool Serial::is_ready(uint16_t port)
{
    return (io::inb(port + REG_LSR) & LSR_TX_EMPTY) != 0;
}

void Serial::putc(char c, uint16_t port)
{
    if (c == '\n')
    {
        putc('\r', port);
    }
    while (!is_ready(port))
    {
        asm volatile("pause");
    }
    io::outb(port + REG_DATA, static_cast<uint8_t>(c));
}

void Serial::write(const char *str, uint16_t port)
{
    if (!str)
        return;
    while (*str)
    {
        putc(*str++, port);
    }
}

void Serial::write_line(const char *str, uint16_t port)
{
    write(str, port);
    putc('\n', port);
}

void Serial::write_hex(uint32_t value, bool prefix, uint16_t port)
{
    static constexpr char HEX_CHARS[] = "0123456789ABCDEF";
    if (prefix)
    {
        write("0x", port);
    }
    for (int shift = 28; shift >= 0; shift -= 4)
    {
        putc(HEX_CHARS[(value >> shift) & 0x0F], port);
    }
}

void Serial::write_dec(uint32_t value, uint16_t port)
{
    if (value == 0)
    {
        putc('0', port);
        return;
    }
    char buf[10];
    int idx = 0;
    while (value > 0 && idx < 10)
    {
        buf[idx++] = static_cast<char>('0' + (value % 10));
        value /= 10;
    }
    while (idx > 0)
    {
        putc(buf[--idx], port);
    }
}