#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include <limine.h>

#include "pmm.h"

#define PMM_MAX_MEMORY (64ULL * 1024 * 1024 * 1024)
#define PMM_MAX_PAGES (PMM_MAX_MEMORY / PAGE_SIZE)
#define PMM_BITMAP_WORDS (PMM_MAX_PAGES / 64)

static uint64_t bitmap[PMM_BITMAP_WORDS];

static uint64_t free_pages;
static uint64_t allocation_hint;
static uint64_t hhdm_offset;

static void bitmap_set(uint64_t page)
{
    bitmap[page / 64] |= 1ULL << (page % 64);
}

static void bitmap_clear(uint64_t page)
{
    bitmap[page / 64] &= ~(1ULL << (page % 64));
}

static bool bitmap_test(uint64_t page)
{
    return (bitmap[page / 64] & (1ULL << (page % 64))) != 0;
}

static void mark_free(uint64_t page)
{
    if (page < PMM_MAX_PAGES && bitmap_test(page))
    {
        bitmap_clear(page);
        free_pages++;
    }
}

void pmm_init(
    struct limine_memmap_response* memory_map,
    uint64_t offset
)
{
    hhdm_offset = offset;
    free_pages = 0;
    allocation_hint = 0;

    for (uint64_t i = 0; i < PMM_BITMAP_WORDS; i++)
    {
        bitmap[i] = UINT64_MAX;
    }

    for (uint64_t i = 0; i < memory_map->entry_count; i++)
    {
        struct limine_memmap_entry* entry =
            memory_map->entries[i];

        if (entry->type != LIMINE_MEMMAP_USABLE)
        {
            continue;
        }

        uint64_t start = entry->base;
        uint64_t end = entry->base + entry->length;

        if (end < start || start >= PMM_MAX_MEMORY)
        {
            continue;
        }

        if (end > PMM_MAX_MEMORY)
        {
            end = PMM_MAX_MEMORY;
        }

        start = (start + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
        end &= ~(PAGE_SIZE - 1);

        for (uint64_t address = start; address < end; address += PAGE_SIZE)
        {
            mark_free(address / PAGE_SIZE);
        }
    }

    /* Keep the first MiB reserved. */
    for (uint64_t address = 0; address < 0x100000; address += PAGE_SIZE)
    {
        uint64_t page = address / PAGE_SIZE;

        if (!bitmap_test(page))
        {
            bitmap_set(page);
            free_pages--;
        }
    }
}

static uint64_t find_contiguous(uint64_t start, uint64_t end, uint64_t count)
{
    if (count == 0 || count > end - start)
    {
        return UINT64_MAX;
    }

    for (uint64_t page = start; page <= end - count; page++)
    {
        uint64_t found = 0;

        while (found < count && !bitmap_test(page + found))
        {
            found++;
        }

        if (found == count)
        {
            return page;
        }

        page += found;
    }

    return UINT64_MAX;
}

uint64_t pmm_alloc_pages(uint64_t count)
{
    if (count == 0 || count > PMM_MAX_PAGES || count > free_pages)
    {
        return 0;
    }

    uint64_t page = find_contiguous(
        allocation_hint,
        PMM_MAX_PAGES,
        count
    );

    if (page == UINT64_MAX)
    {
        page = find_contiguous(
            0,
            allocation_hint,
            count
        );
    }

    if (page == UINT64_MAX)
    {
        return 0;
    }

    for (uint64_t i = 0; i < count; i++)
    {
        bitmap_set(page + i);
    }

    free_pages -= count;
    allocation_hint = page + count;

    return page * PAGE_SIZE;
}

uint64_t pmm_alloc_page(void)
{
    return pmm_alloc_pages(1);
}

void pmm_free_pages(uint64_t physical_address, uint64_t count)
{
    if ((physical_address & (PAGE_SIZE - 1)) != 0)
    {
        return;
    }

    uint64_t first = physical_address / PAGE_SIZE;

    if (first >= PMM_MAX_PAGES || count > PMM_MAX_PAGES - first)
    {
        return;
    }

    for (uint64_t i = 0; i < count; i++)
    {
        uint64_t page = first + i;

        if (bitmap_test(page))
        {
            bitmap_clear(page);
            free_pages++;

            if (page < allocation_hint)
            {
                allocation_hint = page;
            }
        }
    }
}

void pmm_free_page(uint64_t physical_address)
{
    pmm_free_pages(physical_address, 1);
}

uint64_t pmm_get_free_pages(void)
{
    return free_pages;
}

void* pmm_phys_to_virt(uint64_t physical_address)
{
    return (void*)(uintptr_t)(hhdm_offset + physical_address);
}
