#include <stdint.h>
#include <stddef.h>

#include <limine.h>

#include "serial.h"
#include "pmm.h"
#include "vmm.h"
#include "heap.h"
#include "cpuid.h"
#include "gdt.h"
#include "idt.h"
#include "interrupts.h"

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] =
    LIMINE_BASE_REVISION(6);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0
};

static __attribute__((noreturn)) void halt_forever(void)
{
    for (;;)
    {
        __asm__ volatile ("cli; hlt");
    }
}

static void serial_write_decimal(uint64_t value)
{
    char buffer[21];
    unsigned int index = 0;

    if (value == 0)
    {
        serial_write("0");
        return;
    }

    while (value > 0)
    {
        buffer[index++] = '0' + (value % 10);
        value /= 10;
    }

    while (index > 0)
    {
        serial_write_char(buffer[--index]);
    }
}

static void report_cpu(void)
{
    struct cpu_info information;

    cpu_identify(&information);

    serial_write("[CPU] Vendor: ");
    serial_write(information.vendor);
    serial_write("\n");

    serial_write(information.apic
        ? "[CPU] APIC supported.\n"
        : "[CPU] APIC unavailable.\n");

    serial_write(information.nx
        ? "[CPU] NX supported.\n"
        : "[CPU] NX unavailable.\n");

    serial_write(information.long_mode
        ? "[CPU] Long mode supported.\n"
        : "[CPU] Long mode unavailable.\n");
}

void __attribute__((noreturn)) kernel_main(void)
{
    __asm__ volatile ("cli");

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

    if (!memmap_request.response ||
        memmap_request.response->entry_count == 0)
    {
        serial_write("[ERROR] Memory map unavailable.\n");
        halt_forever();
    }

    if (!hhdm_request.response)
    {
        serial_write("[ERROR] HHDM unavailable.\n");
        halt_forever();
    }

    serial_write("[OK] Memory map received.\n");
    serial_write("[OK] HHDM received.\n");

    serial_write("\n[CPU] Initializing processor infrastructure.\n");

    report_cpu();

    gdt_init();
    serial_write("[OK] GDT initialized.\n");

    idt_init();
    serial_write("[OK] IDT initialized.\n");

    pic_init();
    serial_write("[OK] PIC remapped and masked.\n");

    serial_write("\n[MEMORY] Initializing memory management.\n");

    pmm_init(
        (struct limine_memmap_response*)memmap_request.response,
        hhdm_request.response->offset
    );

    serial_write("[OK] Physical memory manager initialized.\n");

    vmm_init(hhdm_request.response->offset);
    serial_write("[OK] Virtual memory manager initialized.\n");

    heap_init();
    serial_write("[OK] Kernel heap initialized.\n");

    serial_write("\n[MEMORY] Available physical memory: ");

    serial_write_decimal(pmm_get_free_pages() * PAGE_SIZE / 1024 / 1024);

    serial_write(" MiB\n");

    serial_write("\n================================\n");
    serial_write(" NEPTUNE ARCADE KERNEL READY\n");
    serial_write("================================\n");

    serial_write("[OK] Milestone 2 initialization complete.\n");

    halt_forever();
}
