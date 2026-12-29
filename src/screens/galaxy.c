/* Systems, distances and markets. galaxy.h and game/parts.h have the calls. */
#include <stdint.h>
#include <string.h>

#include "game/orig.h"
#include "game/parts.h"
#include "game/rnd.h"
#include "game/state.h"
#include "screens/galaxy.h"

#define PAIRS 0xFBC3
#define GOODS 0x91F2
#define GOODS_COUNT 17
#define ALIEN_ITEMS 16
#define TOO_FAR 0xFFFF

uint16_t seeds[3];

static void twist(uint16_t *s)
{
    uint16_t t = s[0] + s[1] + s[2];

    s[0] = s[1];
    s[1] = s[2];
    s[2] = t;
}

void seeds_first(void)
{
    memcpy(seeds, cmdr.seeds, 6);
}

void seeds_next(void)
{
    twist(seeds);
    twist(seeds);
    twist(seeds);
    twist(seeds);
}

void seeds_name(const void *seed, char *to)
{
    uint16_t s[3], at;
    uint8_t n, c;

    memcpy(s, seed, 6);
    for (n = s[0] & 0x40 ? 4 : 3; n; --n) {
        c = (uint8_t)(s[2] >> 8) & 31;
        if (c) {
            at = PAIRS + (uint16_t)(c << 1);
            *to++ = orig_byte(at);
            c = orig_byte(at + 1);
            if (c != '?')
                *to++ = c;
        }
        twist(s);
    }
    *to = 0;
}

static uint16_t square(uint8_t n)
{
    return (uint16_t)n * n;
}

/* The square of a distance: a step along y is half of one along x. */
static uint16_t apart(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1)
{
    uint16_t a, b;

    a = square(x0 > x1 ? x0 - x1 : x1 - x0);
    b = square((uint8_t)(y0 > y1 ? y0 - y1 : y1 - y0) >> 1);
    b += a;
    return b < a ? TOO_FAR : b;
}

/* n * 32768 / d, for n below 2 * d. */
static uint16_t ratio(uint16_t n, uint16_t d)
{
    uint16_t q = 0;
    uint8_t i, out = 0;

    for (i = 0; i < 16; ++i) {
        q <<= 1;
        if (out || n >= d) {
            n -= d;
            q |= 1;
        }
        out = (uint8_t)(n >> 15);
        n <<= 1;
    }
    return q;
}

/* The root of n. Three steps of Newton from 256 on, with 8 bits after the
 * point, are not exact: the result is up to 2 too large, and the original has
 * the same faults in its distances. */
static uint8_t root(uint16_t n)
{
    uint16_t half = 0x8000, guess;
    uint8_t shift = 8, i, out;

    if (n < 0x100) {
        n <<= 8;
        shift = 12;
    } else if (n < 0x1000) {
        n <<= 4;
        shift = 10;
    }
    for (i = 3; ; ) {
        guess = half + (ratio(n, half) >> 1);
        if (!--i)
            return (uint8_t)(guess >> shift);
        out = guess < half;
        half = guess >> 1 | (out ? 0x8000 : 0);
    }
}

void system_data(void)
{
    uint8_t high = (uint8_t)(chosen.seed[1] >> 8), e, g, f;

    e = (uint8_t)(chosen.seed[0] >> 8) & 7;
    g = ((uint8_t)chosen.seed[1] >> 3) & 7;
    if (g < 2)
        e |= 2;
    f = e ^ 7;
    chosen.economy = e;
    chosen.government = g;
    chosen.tech = f + (high & 3) + ((uint8_t)(g + 1) >> 1);
    chosen.population = (chosen.tech << 2) + e + g + 1;
    chosen.productivity = (uint16_t)((uint8_t)((f + 3) * (g + 4)) * (uint16_t)chosen.population) << 3;
}

/* `chosen` from its seeds, with its distance from us. */
static void chosen_make(void)
{
    uint16_t d;

    chosen.y = (uint8_t)(chosen.seed[0] >> 8);
    chosen.x = (uint8_t)(chosen.seed[1] >> 8);
    system_data();
    seeds_name(chosen.seed, chosen.name);
    d = apart(cmdr.here[3], cmdr.here[1], chosen.x, chosen.y);
    chosen.distance = d ? (uint16_t)root(d) << 2 : 0;
}

/* The system nearest to chosen.x, chosen.y. Of two at the same distance it is
 * the later one. */
void *galaxy_find(void)
{
    uint16_t least = TOO_FAR, d;
    uint8_t n = 0;

    seeds_first();
    do {
        d = apart(chosen.x, chosen.y, SEEDS_X, SEEDS_Y);
        if (d != TOO_FAR && d <= least) {
            least = d;
            memcpy(chosen.seed, seeds, 6);
        }
        seeds_next();
    } while (++n);
    chosen_make();
    return 0;
}

uint8_t galaxy_search(const char *name)
{
    char s[9];
    uint8_t n = 0;

    seeds_first();
    do {
        seeds_name(seeds, s);
        if (!strcmp(s, name)) {
            memcpy(chosen.seed, seeds, 6);
            chosen_make();
            return 1;
        }
        seeds_next();
    } while (++n);
    return 0;
}

void *galaxy_next(void)
{
    uint8_t i, b;

    cmdr.galaxy = (cmdr.galaxy + 1) & 7;
    for (i = 0; i < 6; ++i) {
        b = cmdr.seeds[i];
        cmdr.seeds[i] = b << 1 | b >> 7;
    }
    return 0;
}

/* --- the market ------------------------------------------------------------*/

static void market(uint8_t goods)
{
    uint16_t at = GOODS;
    uint8_t n, i, d, e, r, p, q;

    for (n = 0; n < GOODS_COUNT; ++n, at += 4) {
        p = orig_byte(at);
        d = orig_byte(at + 1);
        r = cmdr.market & orig_byte(at + 3);
        e = 0;
        for (i = d & 0x1F; i; --i)
            e += chosen.economy;
        q = orig_byte(at + 2) + r;
        p += r;
        if (d & 0x80) {
            q += e;
            p -= e + 1;
        } else {
            q -= e + 1;
            p += e;
        }
        price[n] = (uint16_t)p << 2;
        if (goods)
            cmdr.stock[n] = q & 0x80 ? 0 : q & 0x3F;
    }
    if (goods)
        cmdr.stock[ALIEN_ITEMS] = 0;
}

void *galaxy_market(void)
{
    cmdr.market = (uint8_t)rnd_seed;
    market(1);
    return 0;
}

/* The goods of a new or a loaded commander are in its data. */
void *galaxy_start(void)
{
    chosen.x = cmdr.here[3];
    chosen.y = cmdr.here[1];
    galaxy_find();
    memcpy(here_name, chosen.name, 9);
    market(0);
    return 0;
}
