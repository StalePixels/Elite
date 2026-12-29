/* The two charts and their cursor. A chart is on Layer 2, the names on the
 * tilemap, and the cursor is a sprite. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "game/parts.h"
#include "game/state.h"
#include "screens/draw.h"
#include "screens/galaxy.h"
#include "screens/tint.h"
#include "screens/keys.h"
#include "screens/say.h"
#include "screens/screens.h"
#include "screens/text.h"

/* The galaxy: x is a pixel, y is half of one. */
#define CHART_TOP 24
#define CHART_BOTTOM 151
#define UNDER_CHART 152
/* The systems near us: 4 pixels for a step along x, 2 along y. */
#define NEAR_X 97
#define NEAR_Y 96
#define NEAR_TOP 25
#define NEAR_BOTTOM 166
#define UNDER_NEAR 165
#define NEAR_WIDE 19            /* how far a system can be from us */
#define NEAR_HIGH 34

/* WORKAROUND(z88dk #1129): the casts of constant sums below. The plain form has
 * none, and the compiler then warns of an overflow that is not there. */

/* The bits of keys[1] and keys[4]. */
#define KEY_LEFT 0x01
#define KEY_RIGHT 0x02
#define KEY_DOWN 0x04
#define KEY_UP 0x08
#define KEY_HOME 0x10
#define KEY_DISTANCE 0x20
#define KEY_FIND 0x40

#define TEXT_FIND 14
#define TEXT_FIND_MOST 8
#define NOT_FOUND SHORT(0x41)

static int16_t cursor_x, cursor_y;      /* where the sprite is */

static uint8_t star_colour(void)
{
    uint8_t e = SEEDS_Y & 7;

    if (((uint8_t)seeds[1] & 0x38) < 0x10)
        e |= 2;
    return COL_STAR + e;
}

/* A cross with an open middle, where we are. */
static void here_mark(uint8_t x, uint8_t y, uint8_t size)
{
    uint8_t n;

    for (n = size >> 1; n <= size; ++n) {
        put_dot((int16_t)x + n, y, COL_RULE_2);
        put_dot((int16_t)x - n, y, COL_RULE_2);
        put_dot(x, (int16_t)y + n, COL_RULE_2);
        put_dot(x, (int16_t)y - n, COL_RULE_2);
    }
}

static void grid(uint8_t step)
{
    uint8_t n;

    for (n = step; n > step - 1; n += step)
        draw_box(n, clip_top, 1, clip_bottom - clip_top + 1, COL_GRID);
    for (n = clip_top + step; n < clip_bottom; n += step)
        draw_box(0, n, 0, 1, COL_GRID);
}

static void reach(uint8_t x, uint8_t y, uint8_t r)
{
    put_disc(x, y, r, COL_REACH);
    grid(32);
    circle(x, y, r, COL_FUEL);
}

/* The title of a chart (0xB73E). */
static void title(uint8_t c)
{
    text_ink = TINT_TITLE;
    at_col(6);
    text_caps = CAPS_ALL;
    say_code(c);
    text_caps = CAPS_MIXED;
    text_ink = TINT_WHITE;
    condition();
    say_code(0x77);
}

/* --- cursor ----------------------------------------------------------------*/

/* Where the cursor belongs. Returns 0 when that is not on the chart. */
static uint8_t cursor_place(int16_t *x, int16_t *y)
{
    if (view == SCREEN_CHART) {
        *x = chosen.x;
        *y = CHART_TOP + (chosen.y >> 1);
        return 1;
    }
    *x = NEAR_X + (((int16_t)chosen.x - cmdr.here[3]) << 2);
    *y = NEAR_Y + (((int16_t)chosen.y - cmdr.here[1]) << 1);
    return *x >= 0 && *x < 256 && *y >= NEAR_TOP && *y <= NEAR_BOTTOM;
}

/* The attributes of the sprite; attribute 3 is 0x40 for none. */
static void sprite(int16_t x, int16_t y, uint8_t third, uint8_t fourth)
{
    IO_SPRITE_SLOT = CURSOR_SPRITE;
    IO_SPRITE_ATTRIBUTE = (uint8_t)x;
    IO_SPRITE_ATTRIBUTE = (uint8_t)y;
    IO_SPRITE_ATTRIBUTE = CURSOR_SLICE << 4 | (x > 255);
    IO_SPRITE_ATTRIBUTE = third;
    IO_SPRITE_ATTRIBUTE = fourth;
}

void chart_leave(void)
{
    sprite(0, 0, 0x40, 0);
}

/* Half of the way that is left, rounded up. */
static int16_t nearer(int16_t from, int16_t to)
{
    int16_t d = to - from;

    if (d > 0)
        return from + ((d + 1) >> 1);
    return from - ((1 - d) >> 1);
}

static void cursor_show(uint8_t at_once)
{
    int16_t x, y;
    uint8_t n;

    if (!cursor_place(&x, &y)) {
        chart_leave();
        cursor_x = x;
        cursor_y = y;
        return;
    }
    if (at_once) {
        cursor_x = x;
        cursor_y = y;
    } else {
        cursor_x = nearer(cursor_x, x);
        cursor_y = nearer(cursor_y, y);
    }
    n = view == SCREEN_CHART ? CURSOR_PATTERN : CURSOR_PATTERN + 1;
    sprite(cursor_x + 32 - 8, cursor_y + 32 - 8, 0xC0 | n >> 1, 0x80 | (n & 1) << 6);
}

/* --- the charts ------------------------------------------------------------*/

void screen_chart(void)
{
    uint8_t n = 0;

    back_draw(BACK_CHART);
    clip_top = CHART_TOP;
    clip_bottom = CHART_BOTTOM;
    reach(cmdr.here[3], CHART_TOP + (cmdr.here[1] >> 1), cmdr.fuel >> 2);
    here_mark(cmdr.here[3], CHART_TOP + (cmdr.here[1] >> 1), 12);
    seeds_first();
    do {
        put_dot(SEEDS_X, CHART_TOP + (SEEDS_Y >> 1), star_colour());
        seeds_next();
    } while (++n);
    draw_box(0, UNDER_CHART, 0, 1, COL_RULE);
    draw_box(0, (uint8_t)(UNDER_CHART + 1), 0, (uint8_t)(191 - UNDER_CHART), COL_GROUND);
    panel(PROMPT_ROW, 22);
    ground_show();
    title(SHORT(0x27));
    cursor_show(1);
}

/* Is the system of `seeds` on the chart? */
static uint8_t is_near(void)
{
    int16_t x = (int16_t)SEEDS_X - cmdr.here[3], y = (int16_t)SEEDS_Y - cmdr.here[1];

    /* The last column and row of the galaxy never show, as the original has
     * it. */
    return x >= -NEAR_WIDE && x < NEAR_WIDE && SEEDS_X != 255 &&
           y >= -NEAR_HIGH && y < NEAR_HIGH && SEEDS_Y != 255;
}

static uint8_t rows_used[24];

/* The name of the system of `seeds` right of it, in its row or in the one
 * above or below, if that is free. */
static void near_name(void)
{
    char s[9];
    uint8_t x = ((SEEDS_X - cmdr.here[3]) << 2) + NEAR_X - 3, row, i;

    /* The height above the bottom row, in pixels, then in rows. */
    i = 82 - ((uint8_t)(SEEDS_Y - cmdr.here[1]) << 1);
    row = 22 - (uint8_t)((uint8_t)(i >> 3) + ((i >> 2) & 1));
    if (rows_used[row]) {
        --row;
        if (row < 3 || rows_used[row]) {
            row += 2;
            if (row >= 23 || rows_used[row])
                return;
        }
    }
    rows_used[row] = 1;
    seeds_name(seeds, s);
    text_x = (x >> 3) + 1;
    text_y = row;
    text_start = 1;
    say_codes(s);
}

void screen_near(void)
{
    uint8_t n = 0, x, y, r;

    back_draw(BACK_CHART);
    clip_top = CHART_TOP;
    clip_bottom = (uint8_t)(UNDER_NEAR - 1);
    reach(NEAR_X, NEAR_Y, cmdr.fuel);
    here_mark(NEAR_X, NEAR_Y, 12);
    seeds_first();
    do {
        if (is_near()) {
            x = ((SEEDS_X - cmdr.here[3]) << 2) + NEAR_X;
            y = ((SEEDS_Y - cmdr.here[1]) << 1) + NEAR_Y;
            r = (uint8_t)(seeds[2] >> 8) & 8 ? 3 : 2;
            put_disc(x, y, r, star_colour());
            put_dot((int16_t)x - 1, (int16_t)y - 1, COL_LIGHT);
        }
        seeds_next();
    } while (++n);
    draw_box(0, UNDER_NEAR, 0, 1, COL_RULE);
    draw_box(0, (uint8_t)(UNDER_NEAR + 1), 0, (uint8_t)(191 - UNDER_NEAR), COL_GROUND);
    panel(PROMPT_ROW, 22);
    ground_show();
    title(SHORT(0x1E));
    memset(rows_used, 0, sizeof rows_used);
    seeds_first();
    do {
        if (is_near())
            near_name();
        seeds_next();
    } while (++n);
    cursor_show(1);
}

/* --- keys ------------------------------------------------------------------*/

/* Name and distance of the chosen system at the bottom (0xB1AF). */
static void chosen_say(void)
{
    prompt_open();
    text_caps = CAPS_ALL;
    text_ink = TINT_TITLE;
    say_code(CODE_CHOSEN);
    text_ink = TINT_WHITE;
    text_caps = CAPS_MIXED;
    draw_line();
    distance_say();
    sound_beep();
}

/* 0xB0E9. The game stands still while the player types. */
static void find(void)
{
    if (!name_ask(TEXT_FIND, TEXT_FIND_MOST, typed_name)) {
        prompt_open();
        return;
    }
    if (galaxy_search(typed_name)) {
        text_caps = CAPS_MIXED;
        chosen_say();
        return;
    }
    text_ink = TINT_BAD;
    say_codes(typed_name);
    text_caps = CAPS_MIXED;
    say_code(NOT_FOUND);
    text_ink = TINT_WHITE;
    sound_beep();
}

void chart_step(void)
{
    uint8_t k = keys[1] & 0x0F, k2 = keys[4] & 0x70;

    if (jump_kind)
        return;
    keys[1] ^= k;
    keys[4] ^= k2;
    if (k & KEY_LEFT && chosen.x > 1)
        --chosen.x;
    if (k & KEY_RIGHT && chosen.x < 254)
        ++chosen.x;
    if (k & KEY_UP)
        chosen.y = chosen.y < 2 ? 0 : chosen.y - 2;
    if (k & KEY_DOWN)
        chosen.y = chosen.y > 253 ? 255 : chosen.y + 2;
    if (k2 & KEY_HOME) {
        chosen.x = cmdr.here[3];
        chosen.y = cmdr.here[1];
    } else if (k2 & KEY_DISTANCE) {
        galaxy_find();
        chosen_say();
    } else if (k2 & KEY_FIND)
        find();
    cursor_show(0);
}
