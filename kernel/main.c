#include <stdint.h>
#include <stddef.h>

#include <limine.h>

#include "serial.h"

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] =
    LIMINE_BASE_REVISION(6);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0
};

static __attribute__((noreturn)) void halt_forever(void)
{
    for (;;)
    {
        __asm__ volatile ("cli; hlt");
    }
}

void __attribute__((noreturn)) kernel_main(void)
{
    serial_initialize();

    serial_write("\n");
    serial_write("================================\n");
    serial_write("       NEPTUNE ARCADE OS\n");
    serial_write("================================\n");

    serial_write("[BOOT] Kernel entry reached.\n");

    if (!LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision))
    {
        serial_write("[ERROR] Unsupported Limine revision.\n");
        halt_forever();
    }

    serial_write("[OK] Limine protocol verified.\n");

    if (memmap_request.response == NULL)
    {
        serial_write("[ERROR] Memory map unavailable.\n");
        halt_forever();
    }

    if (memmap_request.response->entry_count == 0)
    {
        serial_write("[ERROR] Memory map is empty.\n");
        halt_forever();
    }

    serial_write("[OK] Memory map received.\n");

    serial_write("[OK] Kernel initialization complete.\n");

    serial_write("\n");
    serial_write("Neptune Arcade is running.\n");

    halt_forever();
}
