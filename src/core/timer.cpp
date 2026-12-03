#include "timer.hpp"
#include "idt.hpp"
#include "pic.hpp"
#include "io.hpp"

namespace
{

    constexpr uint16_t PIT_CHANNEL0 = 0x40;
    constexpr uint16_t PIT_CMD = 0x43;
    constexpr uint32_t PIT_BASE_HZ = 1193182u;

    // Channel 0, access lo/hi byte, mode 2 (rate generator), binary
    constexpr uint8_t PIT_CMD_CH0_RATE = 0x34;

    volatile uint32_t g_ticks = 0;
    uint32_t g_freq_hz = 1000;

    void pit_irq_handler(CpuRegisters *regs)
    {
        (void)regs;
        g_ticks = g_ticks + 1;
    }

}

namespace timer
{

    void init(uint32_t frequency_hz)
    {
        if (frequency_hz == 0)
        {
            frequency_hz = 1000;
        }
        if (frequency_hz > PIT_BASE_HZ)
        {
            frequency_hz = PIT_BASE_HZ;
        }

        g_freq_hz = frequency_hz;
        g_ticks = 0;

        uint16_t divisor = static_cast<uint16_t>(PIT_BASE_HZ / frequency_hz);
        if (divisor == 0)
        {
            divisor = 1;
        }

        io::outb(PIT_CMD, PIT_CMD_CH0_RATE);
        io::outb(PIT_CHANNEL0, static_cast<uint8_t>(divisor & 0xFF));
        io::outb(PIT_CHANNEL0, static_cast<uint8_t>((divisor >> 8) & 0xFF));

        pic::register_irq(0, pit_irq_handler);
        pic::unmask_irq(0);
    }

    uint32_t frequency()
    {
        return g_freq_hz;
    }

    uint64_t ticks()
    {
        uint32_t val = 0;
        asm volatile("cli");
        val = g_ticks;
        asm volatile("sti");
        return static_cast<uint64_t>(val);
    }

    uint64_t milliseconds()
    {
        const uint32_t t = static_cast<uint32_t>(ticks());
        const uint32_t secs = t / g_freq_hz;
        const uint32_t rem = t - (secs * g_freq_hz);
        return static_cast<uint64_t>(secs) * 1000ULL + static_cast<uint64_t>((rem * 1000u) / g_freq_hz);
    }

    void sleep_ticks(uint64_t delta_ticks)
    {
        if (delta_ticks == 0)
            return;
        const uint64_t target = ticks() + delta_ticks;
        while (ticks() < target)
        {
            asm volatile("sti; hlt");
        }
    }

    void sleep_ms(uint64_t ms)
    {
        if (ms == 0)
            return;

        while (ms > 0)
        {
            const uint32_t chunk = (ms > 1000000ULL) ? 1000000u : static_cast<uint32_t>(ms);
            uint32_t delta = (chunk * g_freq_hz) / 1000u;
            if (delta == 0)
            {
                delta = 1;
            }
            sleep_ticks(static_cast<uint64_t>(delta));
            ms -= chunk;
        }
    }

}