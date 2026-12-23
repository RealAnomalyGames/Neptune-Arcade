
#include <stdint.h>
#include <stddef.h>

#include "graphics.h"

static volatile uint8_t* framebuffer_address;

static uint64_t framebuffer_pitch;
static uint64_t framebuffer_width;
static uint64_t framebuffer_height;

static uint8_t red_size;
static uint8_t red_shift;

static uint8_t green_size;
static uint8_t green_shift;

static uint8_t blue_size;
static uint8_t blue_shift;

static int screen_offset_x;
static int screen_offset_y;

static uint32_t channel_value(uint8_t value, uint8_t size)
{
    if (size == 0)
        return 0;

    uint64_t maximum = (1ULL << size) - 1;

    return (uint32_t)(((uint64_t)value * maximum + 127) / 255);
}

static uint32_t pack_color(uint32_t color)
{
    uint8_t red = (color >> 16) & 0xFF;
    uint8_t green = (color >> 8) & 0xFF;
    uint8_t blue = color & 0xFF;

    return
        (channel_value(red, red_size) << red_shift) |
        (channel_value(green, green_size) << green_shift) |
        (channel_value(blue, blue_size) << blue_shift);
}

int graphics_init(struct limine_framebuffer* framebuffer)
{
    if (!framebuffer)
        return 0;

    if (!framebuffer->address)
        return 0;

    if (framebuffer->bpp != 32)
        return 0;

    if (framebuffer->memory_model != LIMINE_FRAMEBUFFER_RGB)
        return 0;

    if (framebuffer->width < GRAPHICS_WIDTH ||
        framebuffer->height < GRAPHICS_HEIGHT)
        return 0;

    if (framebuffer->pitch < framebuffer->width * 4)
        return 0;

    red_size = framebuffer->red_mask_size;
    red_shift = framebuffer->red_mask_shift;

    green_size = framebuffer->green_mask_size;
    green_shift = framebuffer->green_mask_shift;

    blue_size = framebuffer->blue_mask_size;
    blue_shift = framebuffer->blue_mask_shift;

    if (red_size == 0 || green_size == 0 || blue_size == 0)
        return 0;

    framebuffer_address =
        (volatile uint8_t*)framebuffer->address;

    framebuffer_pitch = framebuffer->pitch;
    framebuffer_width = framebuffer->width;
    framebuffer_height = framebuffer->height;

    screen_offset_x =
        (int)(framebuffer_width - GRAPHICS_WIDTH) / 2;

    screen_offset_y =
        (int)(framebuffer_height - GRAPHICS_HEIGHT) / 2;

    return 1;
}

void graphics_draw_pixel(int x, int y, uint32_t color)
{
    if (!framebuffer_address)
        return;

    if (x < 0 || y < 0 ||
        x >= GRAPHICS_WIDTH || y >= GRAPHICS_HEIGHT)
        return;

    int physical_x = x + screen_offset_x;
    int physical_y = y + screen_offset_y;

    volatile uint32_t* row =
        (volatile uint32_t*)(
            framebuffer_address +
            (uint64_t)physical_y * framebuffer_pitch
        );

    row[physical_x] = pack_color(color);
}

void graphics_clear(uint32_t color)
{
    if (!framebuffer_address)
        return;

    uint32_t packed = pack_color(color);

    for (uint64_t y = 0; y < framebuffer_height; y++)
    {
        volatile uint32_t* row =
            (volatile uint32_t*)(
                framebuffer_address + y * framebuffer_pitch
            );

        for (uint64_t x = 0; x < framebuffer_width; x++)
        {
            row[x] = packed;
        }
    }
}

void graphics_fill_rect(
    int x, int y, int width, int height, uint32_t color
)
{
    if (width <= 0 || height <= 0)
        return;

    int x_end = x + width;
    int y_end = y + height;

    if (x < 0) x = 0;
    if (y < 0) y = 0;

    if (x_end > GRAPHICS_WIDTH)
        x_end = GRAPHICS_WIDTH;

    if (y_end > GRAPHICS_HEIGHT)
        y_end = GRAPHICS_HEIGHT;

    for (int py = y; py < y_end; py++)
    {
        for (int px = x; px < x_end; px++)
        {
            graphics_draw_pixel(px, py, color);
        }
    }
}

void graphics_draw_rect(
    int x, int y, int width, int height, uint32_t color
)
{
    if (width <= 0 || height <= 0)
        return;

    graphics_draw_line(
        x, y, x + width - 1, y, color
    );

    graphics_draw_line(
        x, y + height - 1,
        x + width - 1, y + height - 1, color
    );

    graphics_draw_line(
        x, y, x, y + height - 1, color
    );

    graphics_draw_line(
        x + width - 1, y,
        x + width - 1, y + height - 1, color
    );
}

void graphics_draw_line(
    int x0, int y0, int x1, int y1, uint32_t color
)
{
    int dx = x1 - x0;
    int dy = y1 - y0;

    int sx = dx < 0 ? -1 : 1;
    int sy = dy < 0 ? -1 : 1;

    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;

    int error = dx - dy;

    for (;;)
    {
        graphics_draw_pixel(x0, y0, color);

        if (x0 == x1 && y0 == y1)
            break;

        int twice_error = error * 2;

        if (twice_error > -dy)
        {
            error -= dy;
            x0 += sx;
        }

        if (twice_error < dx)
        {
            error += dx;
            y0 += sy;
        }
    }
}

void graphics_fill_circle(
    int center_x, int center_y, int radius, uint32_t color
)
{
    if (radius < 0)
        return;

    int radius_squared = radius * radius;

    for (int y = -radius; y <= radius; y++)
    {
        for (int x = -radius; x <= radius; x++)
        {
            if (x * x + y * y <= radius_squared)
            {
                graphics_draw_pixel(
                    center_x + x,
                    center_y + y,
                    color
                );
            }
        }
    }
}

void graphics_draw_circle(
    int center_x, int center_y, int radius, uint32_t color
)
{
    if (radius < 0)
        return;

    int x = radius;
    int y = 0;
    int error = 1 - radius;

    while (x >= y)
    {
        graphics_draw_pixel(center_x + x, center_y + y, color);
        graphics_draw_pixel(center_x + y, center_y + x, color);
        graphics_draw_pixel(center_x - y, center_y + x, color);
        graphics_draw_pixel(center_x - x, center_y + y, color);
        graphics_draw_pixel(center_x - x, center_y - y, color);
        graphics_draw_pixel(center_x - y, center_y - x, color);
        graphics_draw_pixel(center_x + y, center_y - x, color);
        graphics_draw_pixel(center_x + x, center_y - y, color);

        y++;

        if (error < 0)
        {
            error += 2 * y + 1;
        }
        else
        {
            x--;
            error += 2 * (y - x) + 1;
        }
    }
}

static uint8_t blend_channel(
    uint8_t first, uint8_t second, uint8_t alpha
)
{
    return (uint8_t)(
        ((uint32_t)second * alpha +
         (uint32_t)first * (255 - alpha)) / 255
    );
}

static uint32_t blend_colors(
    uint32_t first, uint32_t second, uint8_t alpha
)
{
    uint8_t r1 = (first >> 16) & 0xFF;
    uint8_t g1 = (first >> 8) & 0xFF;
    uint8_t b1 = first & 0xFF;

    uint8_t r2 = (second >> 16) & 0xFF;
    uint8_t g2 = (second >> 8) & 0xFF;
    uint8_t b2 = second & 0xFF;

    uint8_t r = blend_channel(r1, r2, alpha);
    uint8_t g = blend_channel(g1, g2, alpha);
    uint8_t b = blend_channel(b1, b2, alpha);

    return ((uint32_t)r << 16) |
           ((uint32_t)g << 8) |
           b;
}

void graphics_fill_rect_alpha(
    int x, int y, int width, int height,
    uint32_t color, uint8_t alpha
)
{
    if (width <= 0 || height <= 0)
        return;

    for (int py = y; py < y + height; py++)
    {
        for (int px = x; px < x + width; px++)
        {
            if (px < 0 || py < 0 ||
                px >= GRAPHICS_WIDTH ||
                py >= GRAPHICS_HEIGHT)
                continue;

            /* The framebuffer is read before blending. */
            int physical_x = px + screen_offset_x;
            int physical_y = py + screen_offset_y;

            volatile uint32_t* row =
                (volatile uint32_t*)(
                    framebuffer_address +
                    (uint64_t)physical_y * framebuffer_pitch
                );

            uint32_t existing = row[physical_x];

            uint8_t r = (existing >> red_shift) & 0xFF;
            uint8_t g = (existing >> green_shift) & 0xFF;
            uint8_t b = (existing >> blue_shift) & 0xFF;

            uint32_t old_color =
                ((uint32_t)r << 16) |
                ((uint32_t)g << 8) | b;

            row[physical_x] =
                pack_color(blend_colors(old_color, color, alpha));
        }
    }
}

static uint32_t interpolate(
    uint32_t first, uint32_t second, uint32_t position,
    uint32_t maximum
)
{
    if (maximum == 0)
        return first;

    uint8_t r1 = (first >> 16) & 0xFF;
    uint8_t g1 = (first >> 8) & 0xFF;
    uint8_t b1 = first & 0xFF;

    uint8_t r2 = (second >> 16) & 0xFF;
    uint8_t g2 = (second >> 8) & 0xFF;
    uint8_t b2 = second & 0xFF;

    uint8_t r = (uint8_t)(
        ((uint32_t)r1 * (maximum - position) +
         (uint32_t)r2 * position) / maximum
    );

    uint8_t g = (uint8_t)(
        ((uint32_t)g1 * (maximum - position) +
         (uint32_t)g2 * position) / maximum
    );

    uint8_t b = (uint8_t)(
        ((uint32_t)b1 * (maximum - position) +
         (uint32_t)b2 * position) / maximum
    );

    return ((uint32_t)r << 16) |
           ((uint32_t)g << 8) | b;
}

void graphics_gradient_vertical(
    int x, int y, int width, int height,
    uint32_t top_color, uint32_t bottom_color
)
{
    if (width <= 0 || height <= 0)
        return;

    for (int row = 0; row < height; row++)
    {
        uint32_t color = interpolate(
            top_color, bottom_color,
            (uint32_t)row,
            (uint32_t)(height - 1)
        );

        graphics_fill_rect(x, y + row, width, 1, color);
    }
}

void graphics_gradient_horizontal(
    int x, int y, int width, int height,
    uint32_t left_color, uint32_t right_color
)
{
    if (width <= 0 || height <= 0)
        return;

    for (int column = 0; column < width; column++)
    {
        uint32_t color = interpolate(
            left_color, right_color,
            (uint32_t)column,
            (uint32_t)(width - 1)
        );

        graphics_fill_rect(x + column, y, 1, height, color);
    }
}


/* 5x7 bitmap font: digits 0-9, followed by A-Z. */
static const uint8_t font[36][7] =
{
    {14,17,19,21,25,17,14}, /* 0 */
    {4,12,4,4,4,4,14},      /* 1 */
    {14,17,1,2,4,8,31},     /* 2 */
    {30,1,1,14,1,1,30},     /* 3 */
    {2,6,10,18,31,2,2},     /* 4 */
    {31,16,16,30,1,1,30},   /* 5 */
    {14,16,16,30,17,17,14}, /* 6 */
    {31,1,2,4,8,8,8},       /* 7 */
    {14,17,17,14,17,17,14}, /* 8 */
    {14,17,17,15,1,1,14},   /* 9 */

    {14,17,17,31,17,17,17}, /* A */
    {30,17,17,30,17,17,30}, /* B */
    {14,17,16,16,16,17,14}, /* C */
    {30,17,17,17,17,17,30}, /* D */
    {31,16,16,30,16,16,31}, /* E */
    {31,16,16,30,16,16,16}, /* F */
    {14,17,16,23,17,17,15}, /* G */
    {17,17,17,31,17,17,17}, /* H */
    {14,4,4,4,4,4,14},      /* I */
    {7,2,2,2,18,18,12},     /* J */
    {17,18,20,24,20,18,17}, /* K */
    {16,16,16,16,16,16,31}, /* L */
    {17,27,21,21,17,17,17}, /* M */
    {17,25,25,21,19,19,17}, /* N */
    {14,17,17,17,17,17,14}, /* O */
    {30,17,17,30,16,16,16}, /* P */
    {14,17,17,17,21,18,13}, /* Q */
    {30,17,17,30,20,18,17}, /* R */
    {15,16,16,14,1,1,30},   /* S */
    {31,4,4,4,4,4,4},       /* T */
    {17,17,17,17,17,17,14}, /* U */
    {17,17,17,17,17,10,4},  /* V */
    {17,17,17,21,21,21,10}, /* W */
    {17,17,10,4,10,17,17},  /* X */
    {17,17,10,4,4,4,4},     /* Y */
    {31,1,2,4,8,16,31}      /* Z */
};

static uint8_t glyph_row(char character, int row)
{
    if (row < 0 || row >= 7)
        return 0;

    if (character >= 'a' && character <= 'z')
        character -= 32;

    if (character >= '0' && character <= '9')
        return font[character - '0'][row];

    if (character >= 'A' && character <= 'Z')
        return font[10 + character - 'A'][row];

    switch (character)
    {
        case ' ':
            return 0;

        case '.':
            return row == 6 ? 4 : 0;

        case ',':
            return row == 5 ? 4 : (row == 6 ? 8 : 0);

        case ':':
            return (row == 2 || row == 5) ? 4 : 0;

        case ';':
            return row == 2 ? 4 : (row == 5 ? 4 : (row == 6 ? 8 : 0));

        case '-':
            return row == 3 ? 14 : 0;

        case '_':
            return row == 6 ? 31 : 0;

        case '!':
            return row < 5 ? 4 : (row == 6 ? 4 : 0);

        case '?':
            return (row == 0 || row == 3) ? 14 :
                   (row == 1 ? 17 :
                   (row == 2 ? 2 :
                   (row == 4 ? 4 : 0)));

        case '/':
            return (uint8_t)(1 << (row > 4 ? 0 : 4 - row));

        case '\\':
            return (uint8_t)(1 << (row > 4 ? 4 : row));

        case '(':
            return row == 0 || row == 6 ? 2 :
                   row == 1 || row == 5 ? 4 : 8;

        case ')':
            return row == 0 || row == 6 ? 8 :
                   row == 1 || row == 5 ? 4 : 2;

        case '[':
            return row == 0 || row == 6 ? 14 : 8;

        case ']':
            return row == 0 || row == 6 ? 14 : 2;

        case '+':
            return row == 3 ? 14 :
                   (row == 1 || row == 2 || row == 4 || row == 5) ? 4 : 0;

        case '=':
            return row == 2 || row == 4 ? 14 : 0;

        case '*':
            return row == 1 || row == 3 || row == 5 ? 21 : 10;

        case '#':
            return row == 1 || row == 5 ? 10 : 31;

        case '%':
            return row == 0 || row == 6 ? 17 :
                   row == 1 || row == 5 ? 2 :
                   row == 2 || row == 4 ? 4 : 8;

        case '\'':
            return row == 0 ? 4 : 0;

        case '"':
            return row == 0 ? 10 : 0;

        case '<':
            return row == 0 || row == 6 ? 2 :
                   row == 1 || row == 5 ? 4 : 8;

        case '>':
            return row == 0 || row == 6 ? 8 :
                   row == 1 || row == 5 ? 4 : 2;

        default:
            return 0;
    }
}

void graphics_draw_char(
    int x, int y, char character,
    uint32_t color, int scale
)
{
    if (scale < 1)
        scale = 1;

    for (int row = 0; row < 7; row++)
    {
        uint8_t bits = glyph_row(character, row);

        for (int column = 0; column < 5; column++)
        {
            if (bits & (1 << (4 - column)))
            {
                graphics_fill_rect(
                    x + column * scale,
                    y + row * scale,
                    scale,
                    scale,
                    color
                );
            }
        }
    }
}

void graphics_draw_text(
    int x, int y, const char* text,
    uint32_t color, int scale
)
{
    if (!text)
        return;

    if (scale < 1)
        scale = 1;

    int origin_x = x;

    while (*text)
    {
        if (*text == '\n')
        {
            x = origin_x;
            y += 10 * scale;
            text++;
            continue;
        }

        graphics_draw_char(x, y, *text, color, scale);

        x += 6 * scale;
        text++;
    }
}
