/* Boxes, circles and the grounds. draw.h has the calls. */
#include <stdint.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "mem/mem.h"
#include "game/parts.h"
#include "game/state.h"
#include "screens/draw.h"
#include "screens/say.h"
#include "screens/screens.h"

#define WINDOW 0x4000
#define SUN_X 182
#define SUN_Y 118
#define MAP_PAGE 10

uint8_t clip_top, clip_bottom;

/* The page of row y in MMU 2. Returns the start of the row. */
static uint8_t *row_open(uint8_t y)
{
    sp_mmu_slot_map(2, (hidden_bank << 1) + (y >> 5));
    return (uint8_t *)(WINDOW | (uint16_t)(y & 31) << 8);
}

static void close(void)
{
    sp_mmu_slot_map(2, MAP_PAGE);
}

void draw_box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour)
{
    uint8_t rows;

    if (!w) {
        for (; h; h -= rows, y += rows) {
            rows = 32 - (y & 31);
            if (rows > h)
                rows = h;
            sp_dma_fill(row_open(y), (uint16_t)rows << 8, colour);
        }
    } else {
        for (; h; --h, ++y)
            sp_dma_fill(row_open(y) + x, w, colour);
    }
    close();
}

void put_dot(int16_t x, int16_t y, uint8_t colour)
{
    if (x < 0 || x > 255 || y < clip_top || y > clip_bottom)
        return;
    row_open((uint8_t)y)[(uint8_t)x] = colour;
    close();
}

void circle(int16_t x, int16_t y, uint8_t r, uint8_t colour)
{
    int16_t a = 0, b = r, d = 1 - (int16_t)r;

    while (a <= b) {
        put_dot(x + a, y + b, colour);
        put_dot(x - a, y + b, colour);
        put_dot(x + a, y - b, colour);
        put_dot(x - a, y - b, colour);
        put_dot(x + b, y + a, colour);
        put_dot(x - b, y + a, colour);
        put_dot(x + b, y - a, colour);
        put_dot(x - b, y - a, colour);
        ++a;
        if (d < 0)
            d += (a << 1) + 1;
        else {
            --b;
            d += ((a - b) << 1) + 1;
        }
    }
}

/* One row of a disc, cut at the sides of the screen and at the window. */
static void span(int16_t from, int16_t to, int16_t y, uint8_t colour)
{
    if (y < clip_top || y > clip_bottom || to < 0 || from > 255)
        return;
    if (from < 0)
        from = 0;
    if (to > 255)
        to = 255;
    sp_dma_fill(row_open((uint8_t)y) + from, to - from + 1, colour);
}

void put_disc(int16_t x, int16_t y, uint8_t r, uint8_t colour)
{
    uint16_t most = (uint16_t)r * r + r;
    uint8_t up, half = r;

    for (up = 0; up <= r; ++up) {
        while ((uint16_t)half * half + (uint16_t)up * up > most)
            --half;
        span(x - half, x + half, y - up, colour);
        if (up)
            span(x - half, x + half, y + up, colour);
    }
    close();
}

/* --- the grounds -----------------------------------------------------------*/

#define BAR_H 19
#define BAR_H_HEADS 27          /* with two rows of text */

/* The bar behind the title, light in its middle, with a double rule under it. */
static void bar(uint8_t h)
{
    uint8_t y, i;

    for (y = 0; y < h; ++y) {
        i = y + y < h ? y : h - 1 - y;
        i >>= 1;
        draw_box(0, y, 0, 1, COL_BAR + (i > 3 ? 3 : i));
    }
    draw_box(0, h, 0, 1, COL_RULE);
    draw_box(0, h + 1, 0, 1, COL_GROUND);
    draw_box(0, h + 2, 0, 1, COL_RULE_2);
}

static void bands(uint8_t row, uint8_t n)
{
    for (; n; --n, ++row) {
        if (n & 1)
            draw_box(4, row << 3, 248, 8, COL_BAND);
    }
}

void panel(uint8_t row, uint8_t h)
{
    uint8_t y = (row << 3) - 3;

    draw_box(2, y, 252, h, COL_EDGE);
    draw_box(3, y + 1, 250, h - 2, COL_BOX);
}

/* The planet, lit from the left above. A smaller and lighter disc lies in each
 * one. */
static void world(void)
{
    uint8_t n;

    clip_top = 24;
    clip_bottom = 191;
    for (n = 0; n < 4; ++n)
        put_disc(204 - (n << 3), 104 - (n << 3), 62 - (n << 3) - (n << 2), COL_WORLD + n);
}

static void notice(uint8_t dark, uint8_t mid, uint8_t light)
{
    uint8_t n;

    draw_box(0, 0, 0, 192, dark);
    draw_box(6, 6, 244, 180, light);
    draw_box(7, 7, 242, 178, dark);
    for (n = 10; n < 182; n += 4)
        draw_box(10, n, 236, 1, mid);
}

/* The sun before it explodes, where the original has its circle. */
static void sun_draw(void)
{
    clip_top = 8;
    clip_bottom = 183;
    put_disc(SUN_X, SUN_Y, 61, COL_RED_2);
    put_disc(SUN_X, SUN_Y, 53, COL_RED_3);
    put_disc(SUN_X, SUN_Y, 45, COL_RULE_2);
    put_disc(SUN_X, SUN_Y, 34, COL_YELLOW);
    put_disc(SUN_X, SUN_Y, 18, COL_LIGHT);
}

void back_draw(uint8_t style)
{
    switch (style) {
    case BACK_NOVA:
        notice(COL_RED, COL_RED_2, COL_RED_3);
        sun_draw();
        return;
    case BACK_RED:
        notice(COL_RED, COL_RED_2, COL_RED_3);
        return;
    case BACK_BLUE:
        notice(COL_BAR, COL_BAR_2, COL_RULE);
        return;
    case BACK_VIOLET:
        notice(COL_VIOLET, COL_VIOLET_2, COL_VIOLET_3);
        return;
    }
    draw_box(0, 0, 0, 192, style == BACK_CHART ? 0 : COL_GROUND);
    if (style == BACK_BLUE_BAR) {
        panel(4, 60);
        panel(21, 22);
    }
    bar(style == BACK_BUY ? BAR_H_HEADS : BAR_H);
    switch (style) {
    case BACK_TABLE:
        panel(3, 21);
        bands(6, GOODS_ROWS);
        break;
    case BACK_BUY:
    case BACK_STOCK:
        bands(4, GOODS_ROWS);
        break;
    case BACK_SHOP:
        bands(3, 14);
        break;
    case BACK_WORLD:
        world();
        break;
    }
}
