
#pragma once

#include <stdint.h>
#include <limine.h>

#define GRAPHICS_WIDTH  640
#define GRAPHICS_HEIGHT 480

#define COLOR_BLACK       0x000000
#define COLOR_WHITE       0xFFFFFF
#define COLOR_RED         0xFF0000
#define COLOR_GREEN       0x00FF00
#define COLOR_BLUE        0x0000FF
#define COLOR_GRAY        0x808080
#define COLOR_DARK_GRAY   0x404040
#define COLOR_NAVY        0x000080

int graphics_init(struct limine_framebuffer* framebuffer);

void graphics_clear(uint32_t color);
void graphics_draw_pixel(int x, int y, uint32_t color);

void graphics_fill_rect(
    int x, int y, int width, int height, uint32_t color
);

void graphics_draw_rect(
    int x, int y, int width, int height, uint32_t color
);

void graphics_draw_line(
    int x0, int y0, int x1, int y1, uint32_t color
);

void graphics_fill_circle(
    int center_x, int center_y, int radius, uint32_t color
);

void graphics_draw_circle(
    int center_x, int center_y, int radius, uint32_t color
);

void graphics_gradient_vertical(
    int x, int y, int width, int height,
    uint32_t top_color, uint32_t bottom_color
);

void graphics_gradient_horizontal(
    int x, int y, int width, int height,
    uint32_t left_color, uint32_t right_color
);

void graphics_fill_rect_alpha(
    int x, int y, int width, int height,
    uint32_t color, uint8_t alpha
);

void graphics_draw_char(
    int x, int y, char character,
    uint32_t color, int scale
);

void graphics_draw_text(
    int x, int y, const char* text,
    uint32_t color, int scale
);
