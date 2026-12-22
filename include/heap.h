#pragma once

#include <stddef.h>

void heap_init(void);

void* kmalloc(size_t size);
void* krealloc(void* pointer, size_t size);
void kfree(void* pointer);
