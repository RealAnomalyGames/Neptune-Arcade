#pragma once

#include <stdint.h>
#include <stdbool.h>

#define VMM_PRESENT  0x001ULL
#define VMM_WRITABLE 0x002ULL
#define VMM_USER     0x004ULL
#define VMM_NX       (1ULL << 63)

void vmm_init(uint64_t hhdm_offset);

bool vmm_map_page(
    uint64_t virtual_address,
    uint64_t physical_address,
    uint64_t flags
);

bool vmm_unmap_page(uint64_t virtual_address);

uint64_t vmm_get_physical(uint64_t virtual_address);
uint64_t vmm_get_root(void);
