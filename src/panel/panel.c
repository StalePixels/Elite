/* The instrument panel: the board, the dials and the lamps, in rows 128 to 191
 * of both Layer 2 buffers. docs/map.md, "Instruments", has the places and the
 * values. Each buffer has a list of what it shows, and only a difference is
 * drawn.
 */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "game/orig.h"
#include "game/pages.h"
#include "game/parts.h"
#include "game/state.h"
#include "panel/panel.h"

/* What a buffer shows. The first 11 are the bars, in columns. */
enum {
    SHIELD_FRONT, SHIELD_REAR, FUEL, CABIN, LASER, ALTITUDE, SPEED,
    BANK_1, BANK_2, BANK_3, BANK_4,
    ROLL, PITCH, CONDITION, MISSILES, ECM, STATION, POD, ITEMS
};
#define BARS 11
#define UNKNOWN 0xFF
#define COLUMNS 39              /* of a dial. The next one is the frame */

uint8_t panel_shown[2][ITEMS];
uint8_t panel_now[ITEMS];

uint16_t run_at;
uint8_t run_n, run_ramp;
const uint8_t *run_shades;
uint16_t stamp_at;
const uint8_t *stamp_from;
uint8_t stamp_w, stamp_h;

static const uint8_t shades_bar[5] = {2, 3, 2, 1, 0};
static const uint8_t shades_flat[5] = {0, 0, 0, 0, 0};
static const uint8_t shades_pointer[5] = {2, 2, 1, 1, 0};

/* The level decides the colour of a bar. */
enum { LOW_IS_BAD, HIGH_IS_BAD, PLAIN_FUEL, PLAIN_SPEED };

typedef struct {
    uint16_t at;
    uint8_t kind;
} dial_t;

#define DIAL_LEFT(n) PANEL_AT(24, 9 + 8 * (n))
#define DIAL_RIGHT(n) PANEL_AT(192, 9 + 8 * (n))

static const dial_t dials[BARS] = {
    {DIAL_LEFT(0), LOW_IS_BAD}, {DIAL_LEFT(1), LOW_IS_BAD},
    {DIAL_LEFT(2), PLAIN_FUEL}, {DIAL_LEFT(3), HIGH_IS_BAD},
    {DIAL_LEFT(4), HIGH_IS_BAD}, {DIAL_LEFT(5), LOW_IS_BAD},
    {DIAL_RIGHT(0), PLAIN_SPEED},
    {DIAL_RIGHT(3), LOW_IS_BAD}, {DIAL_RIGHT(4), LOW_IS_BAD},
    {DIAL_RIGHT(5), LOW_IS_BAD}, {DIAL_RIGHT(6), LOW_IS_BAD}
};

/* The lamps, made at the start from the board and the font of the original. */
#define LAMP_OFF 0
#define LAMP_GREEN 1
#define LAMP_YELLOW 2
#define LAMP_RED 3
static const uint8_t lamp_ramps[4] = {RAMP_OFF, RAMP_GREEN, RAMP_YELLOW, RAMP_RED};
static uint8_t lamps_room[4 * 256];     /* the condition, 16x16 */
static uint8_t letters_room[4 * 256];   /* E.C.M. off and on, station off and on, 16x16 */
static uint8_t missiles_room[4 * 64];   /* none, there, armed, locked, 8x8 */
/* The colours of the edge and the inside of each of the four. */
static const uint8_t missile_colours[8] = {
    RAMP_OFF, COL_SHADOW, RAMP_LABEL, (uint8_t)(RAMP_OFF + 2),
    (uint8_t)(RAMP_LABEL + 1), (uint8_t)(RAMP_GREEN + 2),
    (uint8_t)(RAMP_LABEL + 1), (uint8_t)(RAMP_RED + 2)
};
/* WORKAROUND(z88dk #3217): the plain form uses the arrays themselves. z80asm
 * then warns "integer range" for the high byte of their addresses in a bank. */
static uint8_t *lamps = lamps_room, *letters = letters_room, *missiles = missiles_room;
static const uint8_t *ramps = lamp_ramps, *colours = missile_colours;
static uint8_t *now = panel_now;

#define FONT 0xC000             /* where the file has it, from code 0x20 */
#define GLYPH_MISSILE 0x25
#define GLYPH_ECM 0x3B          /* 4 characters, as GLYPH_STATION */
#define GLYPH_STATION 0x5B

static uint8_t ground;

static void glyph_get(uint8_t *to, uint8_t code)
{
    orig_copy(to, FONT + (uint16_t)(code - 0x20) * 8, 8);
}

/* Four characters as one lamp. The last row and, on the right side of the
 * panel, the last column are the frame of the board. */
static void letter_make(uint8_t *off, uint8_t code, uint8_t lit, uint8_t columns)
{
    uint8_t rows[8], part, x, y, at, shade, column;
    uint8_t *on = off + 256;

    memset(off, COL_CLEAR, 512);
    for (part = 0; part < 4; ++part) {
        glyph_get(rows, code + part);
        for (y = 0; y < 8; ++y) {
            at = y * 16;
            if (part & 2)
                at += 128;
            if (at >= 15 * 16)
                break;
            shade = 3 - (at >> 6);
            if (!shade)
                shade = 1;
            column = part & 1 ? 8 : 0;
            for (x = 0x80; x; x >>= 1, ++column) {
                if ((rows[y] & x) && column < columns) {
                    off[at + column] = RAMP_OFF;
                    on[at + column] = lit + shade;
                }
            }
        }
    }
}

static void missiles_make(void)
{
    uint8_t rows[8], y, n, bits, bit, inside;
    uint8_t *to;

    glyph_get(rows, GLYPH_MISSILE);
    memset(missiles, COL_CLEAR, 4 * 64);
    for (n = 0; n < 4; ++n) {
        to = missiles + n * 64;
        for (y = 0; y < 7; ++y) {
            bits = rows[y];
            for (bit = 0x80; bit; bit >>= 1, ++to) {
                inside = (bits & (uint8_t)(bit - 1)) && (uint8_t)(bits >> 1) >= bit;
                if (bits & bit)
                    *to = colours[n * 2];
                else if (inside)
                    *to = colours[n * 2 + 1];
            }
        }
    }
}

/* The light is in the board, in the colours of a lamp that is off. */
static void lamps_make(void)
{
    const uint8_t *from = (const uint8_t *)PANEL_AT(64, 8);
    uint8_t x, y, n, c, at = 0, old = ZXN_READ_REG(REG_MMU2);

    ZXN_WRITE_MMU2(PANEL_PAGE);
    for (y = 0; y < 16; ++y, from += 256 - 16) {
        for (x = 0; x < 16; ++x, ++at) {
            c = *from++ - RAMP_OFF;
            for (n = 0; n < 4; ++n)
                lamps[n * 256 + at] = c < 4 ? ramps[n] + c : COL_CLEAR;
        }
    }
    ZXN_WRITE_MMU2(old);
}

void *panel_setup(void)
{
    lamps_make();
    letter_make(letters, GLYPH_ECM, RAMP_AMBER, 16);
    letter_make(letters + 512, GLYPH_STATION, RAMP_BLUE, 15);
    missiles_make();
    scope_setup();
    return 0;
}

/* The values of this moment. */
static void read_state(void)
{
    uint8_t *p = now, v;

    p[SHIELD_FRONT] = shield_front >> 2;
    p[SHIELD_REAR] = shield_rear >> 2;
    v = cmdr.fuel;
    p[FUEL] = (uint8_t)(v + v + (v >> 2)) >> 2;
    p[CABIN] = cabin_heat >> 2;
    p[LASER] = laser_heat >> 2;
    p[ALTITUDE] = altitude >> 2;
    v = (uint8_t)(rate_speed >> 8);
    p[SPEED] = (uint8_t)(v * 5 + 5) >> 2;
    p[BANK_1] = bank[0] >> 2;
    p[BANK_2] = bank[1] >> 2;
    p[BANK_3] = bank[2] >> 2;
    p[BANK_4] = bank[3] >> 2;
    v = (uint8_t)(rate_roll >> 8);
    p[ROLL] = v & 0x80 ? 0x15 - (v & 0x7F) : 0x15 + v;
    v = (uint8_t)(rate_pitch >> 8);
    p[PITCH] = v & 0x80 ? 0x15 - (v & 0x7F) : 0x15 + v;

    /* An empty shield is red too, whatever is near (0xA4BD). */
    v = LAMP_OFF;
    if (danger == DANGER_FLASH)
        v = pass_count & 2 ? LAMP_RED : LAMP_OFF;
    else if (danger != DANGER_DOCKED) {
        if (danger == DANGER_RED || !shield_front || !shield_rear)
            v = LAMP_RED;
        else
            v = danger == DANGER_YELLOW ? LAMP_YELLOW : LAMP_GREEN;
    }
    p[CONDITION] = v;
    p[MISSILES] = cmdr.missiles | missile_state << 4;
    p[ECM] = ecm_time != 0;
    p[STATION] = near_station != 0;
    p[POD] = cmdr.pod != 0;
}

static uint8_t bar_ramp(uint8_t kind, uint8_t v)
{
    switch (kind) {
    case LOW_IS_BAD:
        return v < 10 ? RAMP_RED : v < 20 ? RAMP_YELLOW : RAMP_GREEN;
    case HIGH_IS_BAD:
        return v >= 30 ? RAMP_RED : v >= 20 ? RAMP_YELLOW : RAMP_GREEN;
    case PLAIN_FUEL:
        return v < 10 ? RAMP_RED : RAMP_AMBER;
    }
    return RAMP_BLUE;
}

static void bar(uint8_t n, uint8_t old, uint8_t v)
{
    const dial_t *d = &dials[n];
    uint8_t ramp;

    if (v > COLUMNS)
        v = COLUMNS;
    ramp = bar_ramp(d->kind, v);
    if (old == UNKNOWN) {
        old = COLUMNS;
        run_n = 0;
    } else {
        if (old > COLUMNS)
            old = COLUMNS;
        run_n = bar_ramp(d->kind, old) == ramp ? old : 0;
    }
    /* run_n is how many columns are right already. */
    if (v > run_n) {
        run_at = d->at + run_n;
        run_n = v - run_n;
        run_ramp = ramp;
        run_shades = shades_bar;
        run_draw();
    }
    if (old > v) {
        run_at = d->at + v;
        run_n = old - v;
        run_ramp = ground;
        run_shades = shades_flat;
        run_draw();
    }
}

/* The pointer is in the 2 columns before column v. */
static void pointer(uint16_t at, uint8_t old, uint8_t v)
{
    run_ramp = ground;
    run_shades = shades_flat;
    if (old == UNKNOWN) {
        run_at = at;
        run_n = COLUMNS;
    } else {
        run_at = at + old - 2;
        run_n = 2;
    }
    run_draw();
    run_at = at + v - 2;
    run_n = 2;
    run_ramp = RAMP_LABEL;
    run_shades = shades_pointer;
    run_draw();
}

static void missiles_draw(uint8_t v)
{
    uint8_t n, state = v >> 4, count = v & 0x0F;

    stamp_w = stamp_h = 8;
    stamp_at = PANEL_AT(24, 56);
    for (n = 1; n <= 4; ++n, stamp_at += 8) {
        /* The last one is the one that flies. */
        stamp_from = missiles + (n > count ? 0 : n == count ? state + 1 : 1) * 64;
        stamp_draw();
    }
    run_at = PANEL_AT(57, 57);
    run_n = 6;
    run_ramp = state == 0 ? RAMP_OFF : state == 1 ? RAMP_GREEN : RAMP_RED;
    run_shades = shades_bar;
    run_draw();
}

static void stamp_16(uint16_t at, const uint8_t *from)
{
    stamp_at = at;
    stamp_from = from;
    stamp_w = stamp_h = 16;
    stamp_draw();
}

/* What changed since buffer `which` was drawn. The panel is at 0x4000. */
static void draw(uint8_t which)
{
    uint8_t *shown = panel_shown[which], n, v, old;

    if (!memcmp(shown, now, ITEMS))
        return;
    ground = now[POD] ? COL_DIAL_POD : COL_DIAL;
    if (shown[POD] != now[POD])
        memset(shown, UNKNOWN, CONDITION);
    for (n = 0; n < ITEMS; ++n) {
        v = now[n];
        old = shown[n];
        if (v == old)
            continue;
        shown[n] = v;
        if (n < BARS) {
            bar(n, old, v);
            continue;
        }
        if (n == ROLL)
            pointer(DIAL_RIGHT(1), old, v);
        else if (n == PITCH)
            pointer(DIAL_RIGHT(2), old, v);
        else if (n == CONDITION)
            stamp_16(PANEL_AT(64, 8), lamps + v * 256);
        else if (n == MISSILES)
            missiles_draw(v);
        else if (n == ECM)
            stamp_16(PANEL_AT(64, 48), letters + v * 256);
        else if (n == STATION)
            stamp_16(PANEL_AT(176, 48), letters + 512 + v * 256);
    }
}

static void draw_in(uint8_t l2_bank)
{
    uint8_t old2 = ZXN_READ_REG(REG_MMU2), old3 = ZXN_READ_REG(REG_MMU3);
    uint8_t page = l2_bank * 2 + 4;

    ZXN_WRITE_MMU2(page);
    ZXN_WRITE_MMU3(page + 1);
    draw(l2_bank == L2_BANK_A ? 0 : 1);
    ZXN_WRITE_MMU2(old2);
    ZXN_WRITE_MMU3(old3);
}

static void board_copy(uint8_t l2_bank)
{
    uint8_t old2 = ZXN_READ_REG(REG_MMU2), old3 = ZXN_READ_REG(REG_MMU3), n;

    for (n = 0; n < 2; ++n) {
        ZXN_WRITE_MMU2(PANEL_PAGE + n);
        ZXN_WRITE_MMU3(l2_bank * 2 + 4 + n);
        sp_dma_copy((const void *)0x4000, (void *)0x6000, 0x2000);
    }
    ZXN_WRITE_MMU2(old2);
    ZXN_WRITE_MMU3(old3);
}

void *panel_enter(void)
{
    memset(panel_shown, UNKNOWN, sizeof(panel_shown));
    read_state();
    board_copy(L2_BANK_A);
    draw_in(L2_BANK_A);
    board_copy(L2_BANK_B);
    draw_in(L2_BANK_B);
    scope_enter();
    scope_draw();
    return 0;
}

void *panel_draw(void)
{
    read_state();
    draw_in(hidden_bank);
    scope_draw();
    return 0;
}

void *panel_sprites(void)
{
    sprites_send();
    return 0;
}

void *panel_leave(void)
{
    uint8_t n;

    /* Bit 6 stays: each sprite has 5 bytes. */
    for (n = 3; n < SPRITES * 5; n += 5)
        sprite_bytes[n] = 0x40;
    sprites_send();
    return 0;
}
