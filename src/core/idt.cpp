#include "idt.hpp"
#include "gdt.hpp"
#include "serial.hpp"

namespace
{

    struct __attribute__((packed)) IdtEntry
    {
        uint16_t offset_low;
        uint16_t selector;
        uint8_t zero;
        uint8_t type_attr;
        uint16_t offset_high;
    };

    struct __attribute__((packed)) IdtPtr
    {
        uint16_t limit;
        uint32_t base;
    };

    constexpr int IDT_ENTRIES = 256;
    constexpr uint8_t INT_GATE_RING0 = 0x8E;

    alignas(8) IdtEntry g_idt[IDT_ENTRIES];
    IdtPtr g_idt_ptr;
    idt::InterruptHandler g_handlers[IDT_ENTRIES];

    // Tipi di errori possibili
    const char *const EXCEPTION_NAMES[32] = {
        "Divide Error",
        "Debug",
        "Non-Maskable Interrupt",
        "Breakpoint",
        "Overflow",
        "Bound Range Exceeded",
        "Invalid Opcode",
        "Device Not Available",
        "Double Fault",
        "Coprocessor Segment Overrun",
        "Invalid TSS",
        "Segment Not Present",
        "Stack-Segment Fault",
        "General Protection Fault",
        "Page Fault",
        "Reserved",
        "x87 Floating-Point Exception",
        "Alignment Check",
        "Machine Check",
        "SIMD Floating-Point Exception",
        "Virtualization Exception",
        "Control Protection Exception",
        "Reserved",
        "Reserved",
        "Reserved",
        "Reserved",
        "Reserved",
        "Reserved",
        "Hypervisor Injection Exception",
        "VMM Communication Exception",
        "Security Exception",
        "Reserved"};

    void set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags)
    {
        g_idt[num].offset_low = static_cast<uint16_t>(base & 0xFFFF);
        g_idt[num].selector = sel;
        g_idt[num].zero = 0;
        g_idt[num].type_attr = flags;
        g_idt[num].offset_high = static_cast<uint16_t>((base >> 16) & 0xFFFF);
    }

    void default_exception_handler(CpuRegisters *regs)
    {
        const char *name = (regs->int_no < 32) ? EXCEPTION_NAMES[regs->int_no] : "Unknown Exception";
        idt::panic(name, regs);
    }

}

extern "C" void idt_flush(uint32_t idt_ptr_addr);

extern "C"
{
    void isr0();
    void isr1();
    void isr2();
    void isr3();
    void isr4();
    void isr5();
    void isr6();
    void isr7();
    void isr8();
    void isr9();
    void isr10();
    void isr11();
    void isr12();
    void isr13();
    void isr14();
    void isr15();
    void isr16();
    void isr17();
    void isr18();
    void isr19();
    void isr20();
    void isr21();
    void isr22();
    void isr23();
    void isr24();
    void isr25();
    void isr26();
    void isr27();
    void isr28();
    void isr29();
    void isr30();
    void isr31();

    void isr_common_handler(CpuRegisters *regs)
    {
        if (regs->int_no < IDT_ENTRIES && g_handlers[regs->int_no])
        {
            g_handlers[regs->int_no](regs);
        }
    }
}

namespace idt
{

    void init()
    {
        for (int i = 0; i < IDT_ENTRIES; ++i)
        {
            g_handlers[i] = nullptr;
            set_gate(static_cast<uint8_t>(i), 0, gdt::KERNEL_CODE_SEL, INT_GATE_RING0);
        }

        using StubFn = void (*)();
        const StubFn stubs[32] = {
            isr0, isr1, isr2, isr3, isr4, isr5, isr6, isr7,
            isr8, isr9, isr10, isr11, isr12, isr13, isr14, isr15,
            isr16, isr17, isr18, isr19, isr20, isr21, isr22, isr23,
            isr24, isr25, isr26, isr27, isr28, isr29, isr30, isr31};

        for (uint8_t i = 0; i < 32; ++i)
        {
            set_gate(i, reinterpret_cast<uint32_t>(stubs[i]), gdt::KERNEL_CODE_SEL, INT_GATE_RING0);
            g_handlers[i] = default_exception_handler;
        }

        g_idt_ptr.limit = static_cast<uint16_t>(sizeof(g_idt) - 1);
        g_idt_ptr.base = reinterpret_cast<uint32_t>(&g_idt[0]);

        idt_flush(reinterpret_cast<uint32_t>(&g_idt_ptr));
    }

    void register_handler(uint8_t vector, InterruptHandler handler)
    {
        g_handlers[vector] = handler;
    }

    [[noreturn]] void panic(const char *reason, const CpuRegisters *regs)
    {
        asm volatile("cli");
        Serial::write_line("\n=== KERNEL PANIC ===");
        Serial::write("Reason: ");
        Serial::write_line(reason ? reason : "Unknown");

        if (regs)
        {
            Serial::write("Vector: ");
            Serial::write_dec(regs->int_no);
            Serial::write(" | Err: ");
            Serial::write_hex(regs->err_code);
            Serial::putc('\n');

            Serial::write("EIP: ");
            Serial::write_hex(regs->eip);
            Serial::write(" | CS: ");
            Serial::write_hex(regs->cs);
            Serial::write(" | EFLAGS: ");
            Serial::write_hex(regs->eflags);
            Serial::putc('\n');

            Serial::write("EAX: ");
            Serial::write_hex(regs->eax);
            Serial::write(" | EBX: ");
            Serial::write_hex(regs->ebx);
            Serial::write(" | ECX: ");
            Serial::write_hex(regs->ecx);
            Serial::write(" | EDX: ");
            Serial::write_hex(regs->edx);
            Serial::putc('\n');

            if (regs->int_no == 14)
            {
                uint32_t cr2 = 0;
                asm volatile("mov %%cr2, %0" : "=r"(cr2));
                Serial::write("CR2: ");
                Serial::write_hex(cr2);
                Serial::putc('\n');
            }
        }

        Serial::write_line("System halted.");
        while (true)
        {
            asm volatile("hlt");
        }
    }
    
    void register_gate(uint8_t vector, uint32_t stub_addr)
    {
        set_gate(vector, stub_addr, gdt::KERNEL_CODE_SEL, INT_GATE_RING0);
    }

}