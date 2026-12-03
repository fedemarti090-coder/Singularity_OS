#include "pic.hpp"
#include "io.hpp"

namespace
{

    constexpr uint16_t PIC1_CMD = 0x20;
    constexpr uint16_t PIC1_DATA = 0x21;
    constexpr uint16_t PIC2_CMD = 0xA0;
    constexpr uint16_t PIC2_DATA = 0xA1;

    constexpr uint8_t ICW1_INIT = 0x10;
    constexpr uint8_t ICW1_ICW4 = 0x01;
    constexpr uint8_t ICW4_8086 = 0x01;
    constexpr uint8_t PIC_EOI = 0x20;

    idt::InterruptHandler g_irq_handlers[16];

    void dispatch_irq(CpuRegisters *regs)
    {
        const uint8_t irq = static_cast<uint8_t>(regs->int_no - pic::IRQ_BASE);
        if (irq < 16 && g_irq_handlers[irq])
        {
            g_irq_handlers[irq](regs);
        }
        pic::send_eoi(irq);
    }

}

extern "C"
{
    void irq0();
    void irq1();
    void irq2();
    void irq3();
    void irq4();
    void irq5();
    void irq6();
    void irq7();
    void irq8();
    void irq9();
    void irq10();
    void irq11();
    void irq12();
    void irq13();
    void irq14();
    void irq15();

    void irq_common_handler(CpuRegisters *regs)
    {
        dispatch_irq(regs);
    }
}

namespace pic
{

    void init()
    {
        for (int i = 0; i < 16; ++i)
        {
            g_irq_handlers[i] = nullptr;
        }

        // ICW1
        io::outb(PIC1_CMD, ICW1_INIT | ICW1_ICW4);
        io::io_wait();
        io::outb(PIC2_CMD, ICW1_INIT | ICW1_ICW4);
        io::io_wait();

        // ICW2
        io::outb(PIC1_DATA, IRQ_BASE);
        io::io_wait();
        io::outb(PIC2_DATA, static_cast<uint8_t>(IRQ_BASE + 8));
        io::io_wait();

        // ICW3
        io::outb(PIC1_DATA, 0x04);
        io::io_wait();
        io::outb(PIC2_DATA, 0x02);
        io::io_wait();

        // ICW4
        io::outb(PIC1_DATA, ICW4_8086);
        io::io_wait();
        io::outb(PIC2_DATA, ICW4_8086);
        io::io_wait();

        // Maschera IRQ
        io::outb(PIC1_DATA, 0xFF);
        io::outb(PIC2_DATA, 0xFF);

        using IrqStubFn = void (*)();
        const IrqStubFn irq_stubs[16] = {irq0, irq1, irq2, irq3, irq4, irq5, irq6, irq7, irq8, irq9, irq10, irq11, irq12, irq13, irq14, irq15};

        for (uint8_t i = 0; i < 16; ++i)
        {
            idt::register_gate(static_cast<uint8_t>(IRQ_BASE + i), reinterpret_cast<uint32_t>(irq_stubs[i]));
        }
    }

    void send_eoi(uint8_t irq)
    {
        if (irq >= 8)
        {
            io::outb(PIC2_CMD, PIC_EOI);
        }
        io::outb(PIC1_CMD, PIC_EOI);
    }

    void mask_irq(uint8_t irq)
    {
        if (irq >= 16)
            return;
        if (irq < 8)
        {
            const uint8_t mask = static_cast<uint8_t>(io::inb(PIC1_DATA) | (1u << irq));
            io::outb(PIC1_DATA, mask);
        }
        else
        {
            const uint8_t bit = static_cast<uint8_t>(irq - 8);
            const uint8_t mask = static_cast<uint8_t>(io::inb(PIC2_DATA) | (1u << bit));
            io::outb(PIC2_DATA, mask);
        }
    }

    void unmask_irq(uint8_t irq)
    {
        if (irq >= 16)
            return;
        if (irq < 8)
        {
            const uint8_t mask = static_cast<uint8_t>(io::inb(PIC1_DATA) & ~(1u << irq));
            io::outb(PIC1_DATA, mask);
        }
        else
        {
            const uint8_t bit = static_cast<uint8_t>(irq - 8);
            const uint8_t mask = static_cast<uint8_t>(io::inb(PIC2_DATA) & ~(1u << bit));
            io::outb(PIC2_DATA, mask);
        }
    }

    void disable_all()
    {
        io::outb(PIC1_DATA, 0xFF);
        io::outb(PIC2_DATA, 0xFF);
    }

    void register_irq(uint8_t irq, idt::InterruptHandler handler)
    {
        if (irq < 16)
        {
            g_irq_handlers[irq] = handler;
        }
    }

}