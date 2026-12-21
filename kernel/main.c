#include <stdint.h>
#include <stddef.h>

#include <limine.h>

#include "serial.h"

__attribute__((used, section(".limine_requests")))
static volatile LIMINE_BASE_REVISION(3);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0
};

__attribute__((noreturn))
void kernel_main(void)
{
    serial_initialize();

    serial_write("\n");
    serial_write("================================\n");
    serial_write("       NEPTUNE ARCADE OS\n");
    serial_write("================================\n");

    if (!LIMINE_BASE_REVISION_SUPPORTED)
    {
        serial_write("[ERROR] Unsupported Limine base revision.\n");

        for (;;)
        {
            __asm__ volatile ("hlt");
        }
    }

    serial_write("[OK] Bootloader handoff successful.\n");

    if (memmap_request.response == NULL)
    {
        serial_write("[ERROR] Memory map unavailable.\n");

        for (;;)
        {
            __asm__ volatile ("hlt");
        }
    }

    serial_write("[OK] Memory map received.\n");

    serial_write("[OK] Kernel initialization complete.\n");

    serial_write("Neptune Arcade is running.\n");

    for (;;)
    {
        __asm__ volatile ("hlt");
    }
}
