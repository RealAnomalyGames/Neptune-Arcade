
#include <stdint.h>

#include "graphics.h"

static const uint8_t font[36][7] =
{
    /* 0-9 */
    {14,17,19,21,25,17,14},
    {4,12,4,4,4,4,14},
    {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2},
    {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14},
    {31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14},

    /* A-Z */
    {14,17,17,31,17,17,17},
    {30,17,17,30,17,17,30},
    {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31},
    {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15},
    {17,17,17,31,17,17,17},
    {14,4,4,4,4,4,14},
    {7,2,2,2,18,18,12},
    {17,18,20,24,20,18,17},
    {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},
    {17,25,21,19,17,17,17},
    {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13},
    {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30},
    {31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4},
    {17,17,17,21,21,21,10},
    {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},
    {31,1,2,4,8,16,31}
};

static int glyph_index(char character)
{
    if (character >= 'a' && character <= 'z')
        character -= 32;

    if (character >= '0' && character <= '9')
        return character - '0';

    if (character >= 'A' && character <= 'Z')
        return 10 + character - 'A';

    return -1;
}

void graphics_draw_char(
    int x, int y, char character,
    uint32_t color, int scale
)
{
    if (scale < 1)
        scale = 1;

    if (character == ' ')
        return;

    int index = glyph_index(character);

    if (index >= 0)
    {
        for (int row = 0; row < 7; row++)
        {
            for (int column = 0; column < 5; column++)
            {
                if (font[index][row] & (1 << (4 - column)))
                {
                    graphics_draw_rect(
                        x + column * scale,
                        y + row * scale,
                        scale,
                        scale,
                        color
                    );
                }
            }
        }

        return;
    }

    /* Simple punctuation and fallback characters. */
    switch (character)
    {
        case '.':
            graphics_draw_rect(x + 2 * scale, y + 6 * scale,
                               scale, scale, color);
            break;

        case ',':
            graphics_draw_rect(x + 2 * scale, y + 6 * scale,
                               scale, scale, color);
            graphics_draw_rect(x + scale, y + 7 * scale,
                               scale, scale, color);
            break;

        case ':':
            graphics_draw_rect(x + 2 * scale, y + 2 * scale,
                               scale, scale, color);
            graphics_draw_rect(x + 2 * scale, y + 5 * scale,
                               scale, scale, color);
            break;

        case '-':
            graphics_draw_rect(x + scale, y + 3 * scale,
                               3 * scale, scale, color);
            break;

        case '!':
            graphics_draw_rect(x + 2 * scale, y,
                               scale, 5 * scale, color);
            graphics_draw_rect(x + 2 * scale, y + 6 * scale,
                               scale, scale, color);
            break;

        case '?':
            graphics_draw_rect(x + scale, y,
                               3 * scale, scale, color);
            graphics_draw_rect(x + 3 * scale, y + scale,
                               scale, 2 * scale, color);
            graphics_draw_rect(x + scale, y + 3 * scale,
                               3 * scale, scale, color);
            graphics_draw_rect(x + 2 * scale, y + 4 * scale,
                               scale, scale, color);
            graphics_draw_rect(x + 2 * scale, y + 6 * scale,
                               scale, scale, color);
            break;

        default:
            graphics_draw_rect_outline(
                x, y, 5 * scale, 7 * scale, color, scale
            );
            break;
    }
}

void graphics_draw_text(
    int x, int y, const char* text,
    uint32_t color, int scale
)
{
    if (text == 0)
        return;

    if (scale < 1)
        scale = 1;

    int start_x = x;

    while (*text)
    {
        if (*text == '\n')
        {
            y += 9 * scale;
            x = start_x;
        }
        else
        {
            graphics_draw_char(x, y, *text, color, scale);
            x += 6 * scale;
        }

        text++;
    }
}
