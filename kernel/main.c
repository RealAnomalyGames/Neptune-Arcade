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
#include "graphics.h"

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] =
    LIMINE_BASE_REVISION(6);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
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

    serial_write("\n[GRAPHICS] Initializing framebuffer renderer.\n");

    if (!framebuffer_request.response ||
        framebuffer_request.response->framebuffer_count == 0)
    {
        serial_write("[ERROR] No framebuffer available.\n");
        halt_forever();
    }

    struct limine_framebuffer* fb =
        framebuffer_request.response->framebuffers[0];

    if (!graphics_init(fb))
    {
        serial_write("[ERROR] Framebuffer initialization failed.\n");
        halt_forever();
    }

    serial_write("[OK] Framebuffer initialized.\n");

    serial_write("[GRAPHICS] Physical resolution: ");
    serial_write_decimal(fb->width);
    serial_write("x");
    serial_write_decimal(fb->height);
    serial_write("\n");

    serial_write("[GRAPHICS] Logical resolution: 640x480.\n");

    /* Render the first Neptune Arcade display test. */
    graphics_clear(RGB(24, 32, 48));

    graphics_draw_gradient(
        0, 0, 640, 480,
        RGB(20, 55, 110),
        RGB(5, 10, 28),
        1
    );

    /* Header banner. */
    graphics_draw_gradient(
        0, 0, 640, 72,
        RGB(245, 245, 245),
        RGB(190, 195, 205),
        1
    );

    graphics_draw_rect_outline(
        12, 12, 616, 48,
        RGB(90, 100, 120), 2
    );

    graphics_draw_text_font(
        30, 27, "NEPTUNE ARCADE",
        RGB(20, 35, 65), 3,
        GRAPHICS_FONT_BOLD
    );

    /* Color and image-rendering test area. */
    graphics_draw_rect(
        30, 105, 580, 190,
        RGB(15, 25, 45)
    );

    graphics_draw_rect_outline(
        30, 105, 580, 190,
        RGB(220, 225, 235), 2
    );

    graphics_draw_gradient(
        50, 125, 540, 45,
        RGB(0, 100, 220),
        RGB(100, 210, 255),
        0
    );

    graphics_draw_gradient(
        50, 185, 260, 85,
        RGB(230, 50, 50),
        RGB(255, 180, 30),
        1
    );

    graphics_draw_gradient(
        330, 185, 260, 85,
        RGB(30, 180, 100),
        RGB(20, 70, 160),
        0
    );

    /* Shape-rendering test. */
    graphics_draw_circle(
        320, 360, 48,
        RGB(240, 240, 245)
    );

    graphics_draw_circle_outline(
        320, 360, 58,
        RGB(90, 180, 255), 4
    );

    graphics_draw_text_font(
        220, 430, "GRAPHICS SYSTEM ONLINE",
        RGB(255, 255, 255), 2,
        GRAPHICS_FONT_REGULAR
    );

    serial_write("[OK] Graphics test screen rendered.\n");

    serial_write("\n[MEMORY] Available physical memory: ");

    serial_write_decimal(pmm_get_free_pages() * PAGE_SIZE / 1024 / 1024);

    serial_write(" MiB\n");

    serial_write("\n================================\n");
    serial_write(" NEPTUNE ARCADE KERNEL READY\n");
    serial_write("================================\n");

    serial_write("[OK] Milestone 2 initialization complete.\n");

    halt_forever();
}
