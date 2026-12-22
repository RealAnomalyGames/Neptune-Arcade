#include <stdint.h>

#include "interrupts.h"
#include "serial.h"

static inline void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}

static void io_wait(void)
{
    outb(0x80, 0);
}

void pic_init(void)
{
    outb(0x20, 0x11);
    io_wait();

    outb(0xA0, 0x11);
    io_wait();

    outb(0x21, 0x20);
    io_wait();

    outb(0xA1, 0x28);
    io_wait();

    outb(0x21, 0x04);
    io_wait();

    outb(0xA1, 0x02);
    io_wait();

    outb(0x21, 0x01);
    io_wait();

    outb(0xA1, 0x01);
    io_wait();

    /* Keep all hardware IRQs masked until drivers are ready. */
    outb(0x21, 0xFF);
    outb(0xA1, 0xFF);
}

static void write_hex(uint64_t value)
{
    static const char digits[] = "0123456789ABCDEF";

    serial_write("0x");

    for (int shift = 60; shift >= 0; shift -= 4)
    {
        serial_write_char(digits[(value >> shift) & 0xF]);
    }
}

void interrupt_dispatch(unsigned long long* registers)
{
    uint64_t vector = registers[15];

    if (vector < 32)
    {
        __asm__ volatile ("cli");

        serial_write("\n[FATAL] CPU exception: ");
        write_hex(vector);

        if (vector == 14)
        {
            uint64_t fault_address;

            __asm__ volatile (
                "mov %%cr2, %0"
                : "=r"(fault_address)
            );

            serial_write("\n[FAULT] Page fault address: ");
            write_hex(fault_address);
        }

        serial_write("\n[SYSTEM] CPU halted.\n");

        for (;;)
        {
            __asm__ volatile ("cli; hlt");
        }
    }

    if (vector >= 32 && vector <= 47)
    {
        if (vector >= 40)
        {
            outb(0xA0, 0x20);
        }

        outb(0x20, 0x20);
    }
}
