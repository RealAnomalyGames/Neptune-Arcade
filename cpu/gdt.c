#include <stdint.h>

#include "gdt.h"

struct gdt_entry
{
    uint64_t value;
};

struct gdt_pointer
{
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

static struct gdt_entry gdt[3];

extern void gdt_flush(struct gdt_pointer* pointer);

void gdt_init(void)
{
    gdt[0].value = 0x0000000000000000ULL;
    gdt[1].value = 0x00AF9A000000FFFFULL;
    gdt[2].value = 0x00CF92000000FFFFULL;

    struct gdt_pointer pointer =
    {
        .limit = sizeof(gdt) - 1,
        .base = (uint64_t)(uintptr_t)gdt
    };

    gdt_flush(&pointer);
}
