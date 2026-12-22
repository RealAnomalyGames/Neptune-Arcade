#pragma once

#include <stdint.h>
#include <stdbool.h>

struct cpu_info
{
    char vendor[13];

    uint32_t maximum_leaf;
    uint32_t maximum_extended_leaf;

    bool apic;
    bool x2apic;
    bool nx;
    bool long_mode;
    bool sse;
    bool sse2;
    bool hypervisor;
};

void cpu_identify(struct cpu_info* information);
