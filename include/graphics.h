
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <limine.h>

#define GRAPHICS_WIDTH  640
#define GRAPHICS_HEIGHT 480

#define RGB(r, g, b) \
    ((((uint32_t)(r) & 0xFF) << 16) | \
     (((uint32_t)(g) & 0xFF) << 8) | \
     ((uint32_t)(b) & 0xFF))

typedef enum
{
    GRAPHICS_FONT_REGULAR,
    GRAPHICS_FONT_BOLD
} graphics_font;

struct graphics_image
{
    uint32_t width;
    uint32_t height;
    const uint8_t* pixels;
};

int graphics_init(struct limine_framebuffer* framebuffer);
int graphics_is_initialized(void);

void graphics_clear(uint32_t color);
void graphics_draw_pixel(int x, int y, uint32_t color);
void graphics_draw_pixel_alpha(int x, int y, uint32_t color, uint8_t alpha);

void graphics_draw_rect(
    int x, int y, int width, int height, uint32_t color
);

void graphics_draw_rect_outline(
    int x, int y, int width, int height,
    uint32_t color, int thickness
);

void graphics_draw_line(
    int x0, int y0, int x1, int y1, uint32_t color
);

void graphics_draw_circle(
    int center_x, int center_y, int radius, uint32_t color
);

void graphics_draw_circle_outline(
    int center_x, int center_y, int radius,
    uint32_t color, int thickness
);

void graphics_draw_gradient(
    int x, int y, int width, int height,
    uint32_t start_color, uint32_t end_color,
    int vertical
);

void graphics_draw_image(
    int x, int y, int width, int height,
    const struct graphics_image* image
);

void graphics_draw_char(
    int x, int y, char character,
    uint32_t color, int scale
);

void graphics_draw_text(
    int x, int y, const char* text,
    uint32_t color, int scale
);

void graphics_draw_char_font(
    int x, int y, char character,
    uint32_t color, int scale,
    graphics_font font
);

void graphics_draw_text_font(
    int x, int y, const char* text,
    uint32_t color, int scale,
    graphics_font font
);
