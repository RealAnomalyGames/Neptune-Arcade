
#include <stdint.h>
#include <stddef.h>

#include "graphics.h"

static struct limine_framebuffer* framebuffer = NULL;
static volatile uint8_t* framebuffer_memory = NULL;

static uint32_t physical_width;
static uint32_t physical_height;
static uint32_t framebuffer_pitch;
static uint16_t framebuffer_bpp;

static uint8_t red_size, red_shift;
static uint8_t green_size, green_shift;
static uint8_t blue_size, blue_shift;

static int initialized = 0;

static uint32_t channel_pack(uint8_t value, uint8_t size, uint8_t shift)
{
    if (size == 0)
        return 0;

    uint64_t maximum = (1ULL << size) - 1;
    uint64_t scaled = ((uint64_t)value * maximum + 127) / 255;

    return (uint32_t)(scaled << shift);
}

static uint8_t channel_unpack(
    uint32_t value,
    uint8_t size,
    uint8_t shift
)
{
    if (size == 0)
        return 0;

    uint64_t maximum = (1ULL << size) - 1;
    uint64_t channel = (value >> shift) & maximum;

    return (uint8_t)((channel * 255 + maximum / 2) / maximum);
}

static uint32_t pack_color(uint32_t color)
{
    uint8_t red = (color >> 16) & 0xFF;
    uint8_t green = (color >> 8) & 0xFF;
    uint8_t blue = color & 0xFF;

    return channel_pack(red, red_size, red_shift) |
           channel_pack(green, green_size, green_shift) |
           channel_pack(blue, blue_size, blue_shift);
}

static uint32_t unpack_color(uint32_t value)
{
    uint8_t red = channel_unpack(value, red_size, red_shift);
    uint8_t green = channel_unpack(value, green_size, green_shift);
    uint8_t blue = channel_unpack(value, blue_size, blue_shift);

    return RGB(red, green, blue);
}

static void write_physical_pixel(
    uint32_t x,
    uint32_t y,
    uint32_t color
)
{
    if (x >= physical_width || y >= physical_height)
        return;

    uint32_t packed = pack_color(color);

    volatile uint8_t* destination =
        framebuffer_memory +
        (uint64_t)y * framebuffer_pitch +
        (uint64_t)x * (framebuffer_bpp / 8);

    destination[0] = packed & 0xFF;
    destination[1] = (packed >> 8) & 0xFF;
    destination[2] = (packed >> 16) & 0xFF;

    if (framebuffer_bpp == 32)
        destination[3] = (packed >> 24) & 0xFF;
}

static uint32_t read_physical_pixel(uint32_t x, uint32_t y)
{
    if (x >= physical_width || y >= physical_height)
        return 0;

    volatile uint8_t* source =
        framebuffer_memory +
        (uint64_t)y * framebuffer_pitch +
        (uint64_t)x * (framebuffer_bpp / 8);

    uint32_t packed =
        (uint32_t)source[0] |
        ((uint32_t)source[1] << 8) |
        ((uint32_t)source[2] << 16);

    if (framebuffer_bpp == 32)
        packed |= (uint32_t)source[3] << 24;

    return unpack_color(packed);
}

static uint32_t blend_channel(
    uint32_t foreground,
    uint32_t background,
    uint8_t alpha
)
{
    return (foreground * alpha +
            background * (255 - alpha) + 127) / 255;
}

static uint32_t blend_color(
    uint32_t foreground,
    uint32_t background,
    uint8_t alpha
)
{
    uint32_t red = blend_channel(
        (foreground >> 16) & 0xFF,
        (background >> 16) & 0xFF,
        alpha
    );

    uint32_t green = blend_channel(
        (foreground >> 8) & 0xFF,
        (background >> 8) & 0xFF,
        alpha
    );

    uint32_t blue = blend_channel(
        foreground & 0xFF,
        background & 0xFF,
        alpha
    );

    return RGB(red, green, blue);
}

int graphics_init(struct limine_framebuffer* fb)
{
    initialized = 0;

    if (fb == NULL || fb->address == NULL)
        return 0;

    if (fb->memory_model != LIMINE_FRAMEBUFFER_MEMORY_MODEL_RGB)
        return 0;

    if (fb->bpp != 24 && fb->bpp != 32)
        return 0;

    if (fb->width == 0 || fb->height == 0)
        return 0;

    if (fb->red_mask_size == 0 ||
        fb->green_mask_size == 0 ||
        fb->blue_mask_size == 0)
        return 0;

    if (fb->red_mask_size + fb->red_mask_shift > fb->bpp ||
        fb->green_mask_size + fb->green_mask_shift > fb->bpp ||
        fb->blue_mask_size + fb->blue_mask_shift > fb->bpp)
        return 0;

    if (fb->pitch < fb->width * (fb->bpp / 8))
        return 0;

    framebuffer = fb;
    framebuffer_memory = (volatile uint8_t*)fb->address;

    physical_width = (uint32_t)fb->width;
    physical_height = (uint32_t)fb->height;
    framebuffer_pitch = (uint32_t)fb->pitch;
    framebuffer_bpp = fb->bpp;

    red_size = fb->red_mask_size;
    red_shift = fb->red_mask_shift;

    green_size = fb->green_mask_size;
    green_shift = fb->green_mask_shift;

    blue_size = fb->blue_mask_size;
    blue_shift = fb->blue_mask_shift;

    initialized = 1;

    graphics_clear(RGB(0, 0, 0));

    return 1;
}

int graphics_is_initialized(void)
{
    return initialized;
}

void graphics_clear(uint32_t color)
{
    if (!initialized)
        return;

    uint32_t packed = pack_color(color);
    uint32_t bytes = framebuffer_bpp / 8;

    for (uint32_t y = 0; y < physical_height; y++)
    {
        volatile uint8_t* row =
            framebuffer_memory + (uint64_t)y * framebuffer_pitch;

        for (uint32_t x = 0; x < physical_width; x++)
        {
            volatile uint8_t* destination = row + x * bytes;

            destination[0] = packed & 0xFF;
            destination[1] = (packed >> 8) & 0xFF;
            destination[2] = (packed >> 16) & 0xFF;

            if (bytes == 4)
                destination[3] = (packed >> 24) & 0xFF;
        }
    }
}

void graphics_draw_pixel(int x, int y, uint32_t color)
{
    if (!initialized ||
        x < 0 || y < 0 ||
        x >= GRAPHICS_WIDTH ||
        y >= GRAPHICS_HEIGHT)
        return;

    uint32_t x0 = ((uint64_t)x * physical_width) / GRAPHICS_WIDTH;
    uint32_t x1 = ((uint64_t)(x + 1) * physical_width) / GRAPHICS_WIDTH;

    uint32_t y0 = ((uint64_t)y * physical_height) / GRAPHICS_HEIGHT;
    uint32_t y1 = ((uint64_t)(y + 1) * physical_height) / GRAPHICS_HEIGHT;

    if (x0 >= physical_width || y0 >= physical_height)
        return;

    if (x1 > physical_width)
        x1 = physical_width;

    if (y1 > physical_height)
        y1 = physical_height;

    for (uint32_t py = y0; py < y1; py++)
    {
        for (uint32_t px = x0; px < x1; px++)
        {
            write_physical_pixel(px, py, color);
        }
    }
}

void graphics_draw_pixel_alpha(
    int x, int y, uint32_t color, uint8_t alpha
)
{
    if (!initialized || alpha == 0)
        return;

    if (alpha == 255)
    {
        graphics_draw_pixel(x, y, color);
        return;
    }

    if (x < 0 || y < 0 ||
        x >= GRAPHICS_WIDTH || y >= GRAPHICS_HEIGHT)
        return;

    uint32_t x0 = ((uint64_t)x * physical_width) / GRAPHICS_WIDTH;
    uint32_t x1 = ((uint64_t)(x + 1) * physical_width) / GRAPHICS_WIDTH;

    uint32_t y0 = ((uint64_t)y * physical_height) / GRAPHICS_HEIGHT;
    uint32_t y1 = ((uint64_t)(y + 1) * physical_height) / GRAPHICS_HEIGHT;

    if (x1 > physical_width)
        x1 = physical_width;

    if (y1 > physical_height)
        y1 = physical_height;

    for (uint32_t py = y0; py < y1; py++)
    {
        for (uint32_t px = x0; px < x1; px++)
        {
            uint32_t background = read_physical_pixel(px, py);
            uint32_t result = blend_color(color, background, alpha);

            write_physical_pixel(px, py, result);
        }
    }
}

void graphics_draw_rect(
    int x, int y, int width, int height, uint32_t color
)
{
    if (!initialized || width <= 0 || height <= 0)
        return;

    int start_x = x < 0 ? 0 : x;
    int start_y = y < 0 ? 0 : y;

    int end_x = x + width;
    int end_y = y + height;

    if (end_x > GRAPHICS_WIDTH)
        end_x = GRAPHICS_WIDTH;

    if (end_y > GRAPHICS_HEIGHT)
        end_y = GRAPHICS_HEIGHT;

    for (int py = start_y; py < end_y; py++)
    {
        for (int px = start_x; px < end_x; px++)
        {
            graphics_draw_pixel(px, py, color);
        }
    }
}

void graphics_draw_rect_outline(
    int x, int y, int width, int height,
    uint32_t color, int thickness
)
{
    if (width <= 0 || height <= 0 || thickness <= 0)
        return;

    if (thickness * 2 > width)
        thickness = (width + 1) / 2;

    if (thickness * 2 > height)
        thickness = (height + 1) / 2;

    graphics_draw_rect(x, y, width, thickness, color);
    graphics_draw_rect(x, y + height - thickness,
                       width, thickness, color);

    graphics_draw_rect(x, y + thickness,
                       thickness, height - thickness * 2, color);

    graphics_draw_rect(x + width - thickness, y + thickness,
                       thickness, height - thickness * 2, color);
}

void graphics_draw_line(
    int x0, int y0, int x1, int y1, uint32_t color
)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int sx = x0 < x1 ? 1 : -1;

    int dy = y1 > y0 ? y0 - y1 : y1 - y0;
    int sy = y0 < y1 ? 1 : -1;

    int error = dx + dy;

    for (;;)
    {
        graphics_draw_pixel(x0, y0, color);

        if (x0 == x1 && y0 == y1)
            break;

        int twice = 2 * error;

        if (twice >= dy)
        {
            error += dy;
            x0 += sx;
        }

        if (twice <= dx)
        {
            error += dx;
            y0 += sy;
        }
    }
}

void graphics_draw_circle(
    int center_x, int center_y, int radius, uint32_t color
)
{
    if (radius < 0)
        return;

    for (int y = -radius; y <= radius; y++)
    {
        for (int x = -radius; x <= radius; x++)
        {
            if (x * x + y * y <= radius * radius)
            {
                graphics_draw_pixel(
                    center_x + x, center_y + y, color
                );
            }
        }
    }
}

void graphics_draw_circle_outline(
    int center_x, int center_y, int radius,
    uint32_t color, int thickness
)
{
    if (radius < 0 || thickness <= 0)
        return;

    int inner = radius - thickness;
    if (inner < 0)
        inner = 0;

    int outer_squared = radius * radius;
    int inner_squared = inner * inner;

    for (int y = -radius; y <= radius; y++)
    {
        for (int x = -radius; x <= radius; x++)
        {
            int distance = x * x + y * y;

            if (distance <= outer_squared &&
                distance >= inner_squared)
            {
                graphics_draw_pixel(
                    center_x + x, center_y + y, color
                );
            }
        }
    }
}

void graphics_draw_gradient(
    int x, int y, int width, int height,
    uint32_t start_color, uint32_t end_color,
    int vertical
)
{
    if (!initialized || width <= 0 || height <= 0)
        return;

    int range = vertical ? height : width;
    if (range <= 0)
        return;

    int sr = (start_color >> 16) & 0xFF;
    int sg = (start_color >> 8) & 0xFF;
    int sb = start_color & 0xFF;

    int er = (end_color >> 16) & 0xFF;
    int eg = (end_color >> 8) & 0xFF;
    int eb = end_color & 0xFF;

    for (int i = 0; i < range; i++)
    {
        int denominator = range > 1 ? range - 1 : 1;

        int red = sr + ((er - sr) * i) / denominator;
        int green = sg + ((eg - sg) * i) / denominator;
        int blue = sb + ((eb - sb) * i) / denominator;

        uint32_t color = RGB(red, green, blue);

        if (vertical)
            graphics_draw_rect(x, y + i, width, 1, color);
        else
            graphics_draw_rect(x + i, y, 1, height, color);
    }
}

void graphics_draw_image(
    int x, int y, int width, int height,
    const struct graphics_image* image
)
{
    if (!initialized || image == NULL ||
        image->pixels == NULL ||
        image->width == 0 || image->height == 0 ||
        width <= 0 || height <= 0)
        return;

    for (int dy = 0; dy < height; dy++)
    {
        uint32_t source_y =
            ((uint64_t)dy * image->height) / height;

        for (int dx = 0; dx < width; dx++)
        {
            uint32_t source_x =
                ((uint64_t)dx * image->width) / width;

            const uint8_t* pixel =
                image->pixels +
                ((uint64_t)source_y * image->width + source_x) * 4;

            uint32_t color = RGB(pixel[0], pixel[1], pixel[2]);

            graphics_draw_pixel_alpha(
                x + dx, y + dy, color, pixel[3]
            );
        }
    }
}
