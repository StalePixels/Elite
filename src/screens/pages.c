/* The screens that only show: data on a system, market prices, status and
 * inventory. */
#include <stdint.h>

#include "game/orig.h"
#include "game/parts.h"
#include "game/state.h"
#include "screens/galaxy.h"
#include "screens/tint.h"
#include "screens/say.h"
#include "screens/screens.h"
#include "screens/text.h"
#include "screens/tiles.h"
#include "screens/trade.h"

#define MISSION_REFUGEES 0x20
#define MISSION_OFFERED 0x80
#define MISSION_CLOAK 0x40

/* A title in capitals, then two empty rows (0xB057). */
static void title(uint8_t c)
{
    text_ink = TINT_TITLE;
    text_caps = CAPS_ALL;
    say_code(c);
    text_caps = CAPS_MIXED;
    text_ink = TINT_WHITE;
    condition();
    say_code(0x77);
}

static void lines(uint8_t n)
{
    for (; n; --n)
        draw_line();
}

/* --- goods -----------------------------------------------------------------*/

void good_name(uint8_t n)
{
    say_code(SHORT(0x30) + n);
}

void good_unit(uint8_t n)
{
    text_start = 0;
    if (n == 13 || n == 14)
        say_code('K');
    if (n >= 13 && n <= 15)
        say_code('G');
    else
        say_code('T');
}

void goods_heads(void)
{
    text_ink = TINT_LABEL;
    say_line(SHORT(0x5F));
    text_ink = TINT_WHITE;
}

uint8_t good_offer(uint8_t n)
{
    uint8_t stock = cmdr.stock[n];

    text_ink = stock ? TINT_WHITE : TINT_DIM;
    good_name(n);
    at_col(13);
    good_unit(n);
    at_col(15);
    text_ink = stock ? TINT_PRICE : TINT_DIM;
    say_number(price[n], 4, 1);
    at_col(23);
    text_ink = stock ? TINT_WHITE : TINT_DIM;
    if (stock) {
        say_number(stock, 2, 0);
        good_unit(n);
    } else {
        say_code(' ');
        say_code('-');
    }
    draw_line();
    text_ink = TINT_WHITE;
    return stock;
}

uint8_t good_hold(uint8_t n)
{
    if (!cmdr.hold[n])
        return 0;
    good_name(n);
    at_col(13);
    text_ink = TINT_PRICE;
    say_number(cmdr.hold[n], 3, 0);
    good_unit(n);
    text_ink = TINT_WHITE;
    return 1;
}

void screen_prices(void)
{
    uint8_t n;

    ground(BACK_TABLE);
    say_long(150);
    title(SHORT(7));
    text_y = 3;
    text_x = 16;
    goods_heads();
    if (witch)
        return;
    for (n = 0; n < GOODS; ++n)
        good_offer(n);
}

void screen_stock(void)
{
    uint8_t n;

    ground(BACK_PLAIN);
    say_long(150);
    title(SHORT(4));
    at_row(3);
    say_code(CODE_FUEL);
    say_line(CODE_CASH);
    if (cmdr.bay)
        say_ink(0x6B, TINT_GOOD);
    draw_line();
    if (cmdr.missions & MISSION_REFUGEES) {
        say_long(12);
        draw_line();
    }
    for (n = 0; n < GOODS; ++n) {
        if (good_hold(n))
            draw_line();
    }
}

/* --- data on a system ------------------------------------------------------*/

void distance_say(void)
{
    if (chosen.distance) {
        say_label(SHORT(0x1F));
        say_number(chosen.distance, 4, 1);
        say_code(SHORT(0x23));
    }
    draw_line();
}

/* Up to three words and who they are, by the bits of the seeds (0xD00F). */
static void people(void)
{
    uint8_t high = (uint8_t)(chosen.seed[2] >> 8), n, kind;

    if (!(chosen.seed[2] & 0x80)) {
        say_code(0xBC);
        return;
    }
    n = (high >> 2) & 7;
    if (n < 3) {
        say_code(0xE3 + n);
        say_code(' ');
    }
    n = high >> 5;
    if (n < 6) {
        say_code(0xE6 + n);
        say_code(' ');
    }
    kind = ((uint8_t)(chosen.seed[0] >> 8) ^ (uint8_t)(chosen.seed[1] >> 8)) & 7;
    if (kind < 6) {
        say_code(0xEC + kind);
        say_code(' ');
    }
    say_code(0xF2 + ((kind + (high & 3)) & 7));
}

/* 0xD06C: the Thargoids attack this system. */
static uint8_t under_attack(void)
{
    uint8_t i;

    if (!cmdr.mission)
        return 0;
    for (i = 0; i < 6; ++i) {
        if (cmdr.seeds[i] != ((const uint8_t *)chosen.seed)[i])
            return 0;
    }
    return 1;
}

void screen_data(void)
{
    galaxy_find();
    ground(BACK_WORLD);
    say_long(150);
    title(SHORT(3));
    at_row(3);
    distance_say();
    draw_line();

    say_long_label(112);
    /* A fault of the original: it has words for average and poor, and calls
     * all of these rich. */
    say_code(chosen.economy == 4 ? SHORT(0x0D) : SHORT(0x0A));
    say_line(SHORT(8) + (chosen.economy >> 2));
    draw_line();

    say_label(SHORT(2));
    say_line(0xB1 + chosen.government);
    draw_line();

    say_label(SHORT(0x24));
    say_number(chosen.tech + 1, 3, 0);
    lines(2);

    say_long_label(215);
    say_number(chosen.population, 0, 1);
    say_line(SHORT(0x26));
    draw_line();

    text_ink = TINT_LABEL;
    say_code('(');
    people();
    say_code('S');
    say_line(')');
    text_ink = TINT_WHITE;
    draw_line();

    say_long_label(111);
    say_number(chosen.productivity, 5, 0);
    say_code(' ');
    say_code('M');
    text_caps = CAPS_ALL;
    say_line(SHORT(0x42));
    text_caps = CAPS_MIXED;
    draw_line();

    say_label(SHORT(0x5A));
    say_number((uint16_t)(((uint8_t)(chosen.seed[2] >> 8) & 15) + 11) << 8 | chosen.x, 5, 0);
    say_code(' ');
    text_start = 0;
    say_code('K');
    say_code('M');
    lines(2);

    if (under_attack()) {
        text_ink = TINT_BAD;
        say_long(222);
        text_ink = TINT_WHITE;
        return;
    }
    text_random();
    say_long(5);
}

/* --- status ----------------------------------------------------------------*/

/* The most kills for each rating, up to a 0xFF, in the original: by the middle
 * byte of the kills, and by the last one when that is not 0. */
#define FEW_KILLS 0xD1E2
#define MANY_KILLS 0xD1E8

/* The next item of the equipment starts below, in the same column. */
static void fitted(uint8_t has, uint8_t c)
{
    if (!has)
        return;
    say_code(c);
    draw_line();
    at_col(5);
}

static void where(uint8_t c)
{
    at_col(21);
    say_code(':');
    say_line(c);
}

void screen_status(void)
{
    uint8_t n, c;
    uint16_t t;

    ground(BACK_PLAIN);
    say_long(150);
    condition();
    text_y = 1;
    text_x = 6;
    text_ink = TINT_TITLE;
    say_code(0x7E);
    text_ink = TINT_WHITE;
    tile_colour(TILE_COL, TILE_ROW + 4, 21, 2, TINT_LABEL);
    at_row(4);
    where(CODE_HERE);
    where(CODE_CHOSEN);
    at_row(6);
    say_code(CODE_FUEL);
    say_code(CODE_CASH);

    say_long_label(113);
    say_code(' ');
    if (!cmdr.legal)
        say_ink(0x12, TINT_GOOD);
    else if (cmdr.legal < 50)
        say_ink(0x13, TINT_PRICE);
    else
        say_ink(0x14, TINT_BAD);
    draw_line();

    say_long_label(114);
    say_code(' ');
    if (cmdr.kills[2]) {
        n = cmdr.kills[2];
        c = 0x1A;
        t = MANY_KILLS;
    } else {
        n = cmdr.kills[1];
        c = 0x15;
        t = FEW_KILLS;
    }
    for (; orig_byte(t) < n; ++t)
        ++c;
    say_line(c);
    draw_line();

    text_ink = TINT_LABEL;
    say_code(0x11);
    text_ink = TINT_WHITE;
    draw_line();
    at_col(5);
    fitted(cmdr.bay, 0x6B);
    fitted(cmdr.scoops, 0x6F);
    if (cmdr.missions & MISSION_OFFERED) {
        say_long(207);
        draw_line();
        at_col(5);
    } else
        fitted(cmdr.ecm, 0x6C);
    fitted(cmdr.bomb, 0x71);
    fitted(cmdr.unit, 0x72);
    fitted(cmdr.docker, 0x73);
    fitted(cmdr.drive, 0x74);
    for (n = 0; n < 4; ++n) {
        c = cmdr.laser[n];
        if (!c)
            continue;
        say_code(0x60 + n);
        say_code(' ');
        fitted(1, c + (c < 3 ? 0x66 : 0x72));
    }
    if (cmdr.missions & MISSION_CLOAK)
        say_code(0x7D);
}
