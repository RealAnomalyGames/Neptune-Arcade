#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "heap.h"
#include "pmm.h"

#define HEAP_ALIGNMENT 16

struct heap_block
{
    size_t size;
    bool free;
    struct heap_block* next;
};

static struct heap_block* blocks;
static bool initialized;

static size_t align_size(size_t size)
{
    return (size + HEAP_ALIGNMENT - 1) & ~(HEAP_ALIGNMENT - 1);
}

static void* expand_heap(size_t required)
{
    uint64_t total = required + sizeof(struct heap_block);

    uint64_t pages = (total + PAGE_SIZE - 1) / PAGE_SIZE;
    uint64_t physical = pmm_alloc_pages(pages);

    if (!physical)
    {
        return 0;
    }

    struct heap_block* block = pmm_phys_to_virt(physical);

    block->size = (size_t)(pages * PAGE_SIZE - sizeof(*block));
    block->free = true;
    block->next = 0;

    if (!blocks)
    {
        blocks = block;
    }
    else
    {
        struct heap_block* current = blocks;

        while (current->next)
        {
            current = current->next;
        }

        current->next = block;
    }

    return block;
}

void heap_init(void)
{
    blocks = 0;
    initialized = true;
}

void* kmalloc(size_t size)
{
    if (!initialized || size == 0)
    {
        return 0;
    }

    size = align_size(size);

    struct heap_block* block = blocks;

    while (block)
    {
        if (block->free && block->size >= size)
        {
            if (block->size >= size + sizeof(*block) + HEAP_ALIGNMENT)
            {
                struct heap_block* split =
                    (void*)((uint8_t*)(block + 1) + size);

                split->size = block->size - size - sizeof(*block);
                split->free = true;
                split->next = block->next;

                block->next = split;
                block->size = size;
            }

            block->free = false;

            return block + 1;
        }

        block = block->next;
    }

    block = expand_heap(size);

    if (!block)
    {
        return 0;
    }

    return kmalloc(size);
}

void kfree(void* pointer)
{
    if (!pointer)
    {
        return;
    }

    struct heap_block* block =
        (struct heap_block*)pointer - 1;

    block->free = true;

    struct heap_block* current = blocks;

    while (current && current->next)
    {
        if (current->free && current->next->free)
        {
            uint8_t* expected =
                (uint8_t*)(current + 1) + current->size;

            if (expected == (uint8_t*)current->next)
            {
                current->size += sizeof(*current->next) +
                                 current->next->size;

                current->next = current->next->next;

                continue;
            }
        }

        current = current->next;
    }
}

void* krealloc(void* pointer, size_t size)
{
    if (!pointer)
    {
        return kmalloc(size);
    }

    if (size == 0)
    {
        kfree(pointer);
        return 0;
    }

    struct heap_block* block =
        (struct heap_block*)pointer - 1;

    if (block->size >= size)
    {
        return pointer;
    }

    void* replacement = kmalloc(size);

    if (!replacement)
    {
        return 0;
    }

    uint8_t* source = pointer;
    uint8_t* destination = replacement;

    for (size_t i = 0; i < block->size; i++)
    {
        destination[i] = source[i];
    }

    kfree(pointer);

    return replacement;
}
