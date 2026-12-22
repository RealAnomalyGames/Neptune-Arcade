#include <stdint.h>
#include <stdbool.h>

#include "pmm.h"
#include "vmm.h"

#define PAGE_MASK 0x000FFFFFFFFFF000ULL
#define ENTRY_PRESENT 0x001ULL
#define ENTRY_WRITABLE 0x002ULL
#define ENTRY_USER 0x004ULL
#define ENTRY_HUGE 0x080ULL

static uint64_t* root_table;
static uint64_t hhdm;

static void zero_page(uint64_t* page)
{
    for (uint64_t i = 0; i < 512; i++)
    {
        page[i] = 0;
    }
}

static bool canonical_address(uint64_t address)
{
    uint64_t upper = address >> 47;

    return upper == 0 || upper == 0x1FFFF;
}

static uint64_t* next_table(uint64_t* parent, uint64_t index, uint64_t flags)
{
    uint64_t entry = parent[index];

    if (entry & ENTRY_PRESENT)
    {
        if (entry & ENTRY_HUGE)
        {
            return 0;
        }

        return pmm_phys_to_virt(entry & PAGE_MASK);
    }

    uint64_t physical = pmm_alloc_page();

    if (physical == 0)
    {
        return 0;
    }

    uint64_t* table = pmm_phys_to_virt(physical);

    zero_page(table);

    parent[index] = physical | ENTRY_PRESENT | ENTRY_WRITABLE;

    if (flags & ENTRY_USER)
    {
        parent[index] |= ENTRY_USER;
    }

    return table;
}

void vmm_init(uint64_t hhdm_offset)
{
    hhdm = hhdm_offset;

    uint64_t cr3;

    __asm__ volatile ("mov %%cr3, %0" : "=r"(cr3));

    root_table = pmm_phys_to_virt(cr3 & PAGE_MASK);
}

bool vmm_map_page(
    uint64_t virtual_address,
    uint64_t physical_address,
    uint64_t flags
)
{
    if (!canonical_address(virtual_address))
    {
        return false;
    }

    if ((virtual_address & (PAGE_SIZE - 1)) != 0 ||
        (physical_address & (PAGE_SIZE - 1)) != 0)
    {
        return false;
    }

    uint64_t pml4_index = (virtual_address >> 39) & 0x1FF;
    uint64_t pdpt_index = (virtual_address >> 30) & 0x1FF;
    uint64_t pd_index = (virtual_address >> 21) & 0x1FF;
    uint64_t pt_index = (virtual_address >> 12) & 0x1FF;

    uint64_t* pdpt = next_table(root_table, pml4_index, flags);

    if (!pdpt)
    {
        return false;
    }

    uint64_t* pd = next_table(pdpt, pdpt_index, flags);

    if (!pd)
    {
        return false;
    }

    uint64_t* pt = next_table(pd, pd_index, flags);

    if (!pt)
    {
        return false;
    }

    pt[pt_index] = (physical_address & PAGE_MASK) |
                   ENTRY_PRESENT |
                   (flags & (ENTRY_WRITABLE | ENTRY_USER | VMM_NX));

    __asm__ volatile (
        "invlpg (%0)"
        :
        : "r"(virtual_address)
        : "memory"
    );

    return true;
}

bool vmm_unmap_page(uint64_t virtual_address)
{
    if (!canonical_address(virtual_address))
    {
        return false;
    }

    uint64_t pml4_index = (virtual_address >> 39) & 0x1FF;
    uint64_t pdpt_index = (virtual_address >> 30) & 0x1FF;
    uint64_t pd_index = (virtual_address >> 21) & 0x1FF;
    uint64_t pt_index = (virtual_address >> 12) & 0x1FF;

    uint64_t* pdpt = root_table[pml4_index] & ENTRY_PRESENT
        ? pmm_phys_to_virt(root_table[pml4_index] & PAGE_MASK)
        : 0;

    if (!pdpt)
    {
        return false;
    }

    uint64_t* pd = pdpt[pdpt_index] & ENTRY_PRESENT
        ? pmm_phys_to_virt(pdpt[pdpt_index] & PAGE_MASK)
        : 0;

    if (!pd)
    {
        return false;
    }

    uint64_t* pt = pd[pd_index] & ENTRY_PRESENT
        ? pmm_phys_to_virt(pd[pd_index] & PAGE_MASK)
        : 0;

    if (!pt || !(pt[pt_index] & ENTRY_PRESENT))
    {
        return false;
    }

    pt[pt_index] = 0;

    __asm__ volatile (
        "invlpg (%0)"
        :
        : "r"(virtual_address)
        : "memory"
    );

    return true;
}

uint64_t vmm_get_physical(uint64_t virtual_address)
{
    if (!canonical_address(virtual_address))
    {
        return 0;
    }

    uint64_t pml4_index = (virtual_address >> 39) & 0x1FF;
    uint64_t pdpt_index = (virtual_address >> 30) & 0x1FF;
    uint64_t pd_index = (virtual_address >> 21) & 0x1FF;
    uint64_t pt_index = (virtual_address >> 12) & 0x1FF;

    uint64_t entry = root_table[pml4_index];

    if (!(entry & ENTRY_PRESENT))
    {
        return 0;
    }

    uint64_t* pdpt = pmm_phys_to_virt(entry & PAGE_MASK);

    entry = pdpt[pdpt_index];

    if (!(entry & ENTRY_PRESENT))
    {
        return 0;
    }

    if (entry & ENTRY_HUGE)
    {
        return (entry & 0x000FFFFFC0000000ULL) |
               (virtual_address & 0x3FFFFFFFULL);
    }

    uint64_t* pd = pmm_phys_to_virt(entry & PAGE_MASK);

    entry = pd[pd_index];

    if (!(entry & ENTRY_PRESENT))
    {
        return 0;
    }

    if (entry & ENTRY_HUGE)
    {
        return (entry & 0x000FFFFFFFE00000ULL) |
               (virtual_address & 0x1FFFFFULL);
    }

    uint64_t* pt = pmm_phys_to_virt(entry & PAGE_MASK);

    entry = pt[pt_index];

    if (!(entry & ENTRY_PRESENT))
    {
        return 0;
    }

    return (entry & PAGE_MASK) |
           (virtual_address & (PAGE_SIZE - 1));
}

uint64_t vmm_get_root(void)
{
    return (uint64_t)(uintptr_t)root_table - hhdm;
}
