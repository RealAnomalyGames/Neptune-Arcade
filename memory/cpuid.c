#include <stdint.h>
#include <stdbool.h>

#include "cpuid.h"

static void cpuid(
    uint32_t leaf,
    uint32_t subleaf,
    uint32_t* a,
    uint32_t* b,
    uint32_t* c,
    uint32_t* d
)
{
    __asm__ volatile (
        "cpuid"
        : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d)
        : "a"(leaf), "c"(subleaf)
    );
}

void cpu_identify(struct cpu_info* information)
{
    uint32_t a, b, c, d;

    cpuid(0, 0, &a, &b, &c, &d);

    information->maximum_leaf = a;

    *(uint32_t*)&information->vendor[0] = b;
    *(uint32_t*)&information->vendor[4] = d;
    *(uint32_t*)&information->vendor[8] = c;

    information->vendor[12] = '\0';

    cpuid(0x80000000, 0, &a, &b, &c, &d);

    information->maximum_extended_leaf = a;

    information->apic = false;
    information->x2apic = false;
    information->nx = false;
    information->long_mode = false;
    information->sse = false;
    information->sse2 = false;
    information->hypervisor = false;

    if (information->maximum_leaf >= 1)
    {
        cpuid(1, 0, &a, &b, &c, &d);

        information->apic = (d & (1U << 9)) != 0;
        information->sse = (d & (1U << 25)) != 0;
        information->sse2 = (d & (1U << 26)) != 0;

        information->x2apic = (c & (1U << 21)) != 0;
        information->hypervisor = (c & (1U << 31)) != 0;
    }

    if (information->maximum_extended_leaf >= 0x80000001)
    {
        cpuid(0x80000001, 0, &a, &b, &c, &d);

        information->long_mode = (d & (1U << 29)) != 0;
        information->nx = (d & (1U << 20)) != 0;
    }
}
