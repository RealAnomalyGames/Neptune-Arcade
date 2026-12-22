#pragma once

#include <stdint.h>
#include <stdbool.h>

struct limine_memmap_response;

#define PAGE_SIZE 4096ULL

void pmm_init(
    struct limine_memmap_response* memory_map,
    uint64_t hhdm_offset
);

uint64_t pmm_alloc_page(void);
uint64_t pmm_alloc_pages(uint64_t count);

void pmm_free_page(uint64_t physical_address);
void pmm_free_pages(uint64_t physical_address, uint64_t count);

uint64_t pmm_get_free_pages(void);
void* pmm_phys_to_virt(uint64_t physical_address);
