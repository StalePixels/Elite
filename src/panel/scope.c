/* The scanner, the compass and the sights, all of them hardware sprites.
 * docs/map.md, "Instruments", has the places.
 *
 * Sprites 0 to 28, 4 bits a pixel, patterns 0 to 26 and colours 0 to 111 of
 * the first sprite palette. scope_draw works out all attributes for the picture
 * in the hidden buffer. sprites_send only sends them, so it is short.
 *
 * Once a pass, each ship gets its place on the scanner from the state. Between
 * passes the ships turn about us with the roll and pitch of this moment, for
 * pass_step / pass_length of a pass, as in the view.
 */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "sprite/sprite.h"
#include "game/parts.h"
#include "game/state.h"
#include "panel/panel.h"

/* Patterns. A stick of n rows is pattern n - 1. */
#define STICK_MOST 16
#define PATTERN_DOT 16
#define PATTERN_COMPASS 17      /* in front, then behind */
#define PATTERN_SIGHTS 19       /* for each laser: to the right, down */
#define PATTERNS 27

/* Sprites. */
                                /* 3 for each ship: two for its stick, the dot */
#define FIRST_COMPASS 24
#define FIRST_SIGHT 25

/* The groups of 16 colours. Pixel 3 is transparent. */
enum { KIND_OTHER, KIND_HOSTILE, KIND_BASE, KIND_ROCKET, KIND_CARGO, SLICE_COMPASS,
    SLICE_SIGHTS, SLICES };
#define IN_COMPASS (uint8_t)(SLICE_COMPASS << 4)
#define IN_SIGHTS (uint8_t)(SLICE_SIGHTS << 4)
#define NONE 3
#define PIXEL_DOT 1
#define PIXEL_STICK 2
#define PIXEL_SIGHT 4           /* and the dim one after it, for each laser */

/* A sprite at (32, 32) is at the first pixel of Layer 2. */
#define AT_X(x) ((x) + 32)
#define AT_PANEL(y) ((y) + 32 + 128)

/* The centre of the view: x of Layer 2, y of a sprite. */
#define SIGHT_X 128
#define SIGHT_Y (64 + 32)

uint8_t sprite_bytes[SPRITES * 5];

static blip_t blips_room[SLOTS];
/* WORKAROUND(z88dk #3217): the plain form uses the arrays themselves. z80asm
 * then warns "integer range" for the high byte of their addresses in a bank. */
static blip_t *blips = blips_room;


static uint8_t last_pass, last_step;
static uint8_t anew;
static int8_t compass_x, compass_y;
static uint8_t compass_is_behind, last_laser;

static uint8_t picture[128];

static void dot(uint8_t x, uint8_t y, uint8_t c)
{
    uint8_t *p = picture + y * 8 + (x >> 1);

    *p = x & 1 ? (*p & 0xF0) | c : (*p & 0x0F) | c << 4;
}

static void blank(void)
{
    memset(picture, NONE << 4 | NONE, sizeof(picture));
}

/* One arm of the sights, from 8 to 16 pixels from the centre. It lies along x
 * or y from 0 to 8, with its axis at 3. */
static void arm_dot(uint8_t down, uint8_t along, uint8_t across, uint8_t c)
{
    if (down)
        dot(across, along, c);
    else
        dot(along, across, c);
}

static void sight_make(uint8_t laser, uint8_t down)
{
    uint8_t i, light = PIXEL_SIGHT + laser * 2, dim = light + 1;

    blank();
    for (i = 0; i <= 8; ++i) {
        switch (laser) {
        case 0:                         /* pulse: a line */
            arm_dot(down, i, 3, light);
            break;
        case 1:                         /* beam: two lines */
            arm_dot(down, i, 2, light);
            arm_dot(down, i, 4, light);
            break;
        case 2:                         /* mining: a line with a bar at its end */
            arm_dot(down, i, 3, i < 7 ? dim : light);
            if (i < 7)
                arm_dot(down, 8, i, light);
            break;
        case 3:                         /* military: a point that aims inwards */
            arm_dot(down, i, 3, light);
            if (i >= 3) {
                arm_dot(down, i, i < 6 ? 2 : 1, dim);
                arm_dot(down, i, i < 6 ? 4 : 5, dim);
            }
            break;
        }
    }
}

/* Colours in the form of an .nxp file: RRRGGGBB, then the low bit of blue. */
#define RGB(r, g, b) (uint8_t)((r) << 5 | (g) << 2 | (b) >> 1), (b) & 1

static const uint8_t blip_colours[5][4] = {
    {RGB(7, 7, 7), RGB(4, 4, 5)},       /* others */
    {RGB(7, 2, 1), RGB(5, 0, 0)},       /* hostile */
    {RGB(3, 7, 7), RGB(0, 4, 6)},       /* the station */
    {RGB(7, 7, 0), RGB(5, 4, 0)},       /* a missile */
    {RGB(3, 7, 1), RGB(1, 4, 0)}        /* what can be scooped */
};
static const uint8_t compass_colours[4] = {RGB(7, 7, 3), RGB(6, 4, 0)};
static const uint8_t sight_colours[16] = {
    RGB(2, 7, 2), RGB(0, 4, 0),         /* pulse */
    RGB(2, 7, 7), RGB(0, 4, 5),         /* beam */
    RGB(7, 6, 1), RGB(5, 3, 0),         /* mining */
    RGB(7, 3, 2), RGB(5, 0, 0)          /* military */
};

static void colours_put(uint8_t first, const uint8_t *from, uint8_t n)
{
    ZXN_NEXTREGA(0x40, first);
    for (n *= 2; n; --n)
        ZXN_NEXTREGA(0x44, *from++);
}

void scope_setup(void)
{
    uint8_t n, i, old;

    /* The selected palette stays what it was, for the code of others. */
    old = ZXN_READ_REG(0x43);
    ZXN_NEXTREGA(0x43, (old & 0x0F) | 0x20);
    for (n = 0; n < 5; ++n)
        colours_put(n * 16 + PIXEL_DOT, blip_colours[n], 2);
    colours_put(SLICE_COMPASS * 16 + PIXEL_DOT, compass_colours, 2);
    colours_put(SLICE_SIGHTS * 16 + PIXEL_SIGHT, sight_colours, 8);
    ZXN_NEXTREGA(0x43, old);

    blank();
    for (n = 0; n < STICK_MOST; ++n) {
        dot(0, n, PIXEL_STICK);
        sp_spr_4bpp_pattern_upload(n, 1, picture);
    }
    blank();
    for (i = 0; i < 3; ++i) {
        dot(i, 0, PIXEL_DOT);
        dot(i, 1, PIXEL_DOT);
    }
    sp_spr_4bpp_pattern_upload(PATTERN_DOT, 1, picture);

    /* Full, with its corners cut, then a ring of 4x4. */
    blank();
    for (i = 0; i < 16; ++i)
        if (i != 0 && i != 3 && i != 12 && i != 15)
            dot(i & 3, i >> 2, PIXEL_DOT);
    sp_spr_4bpp_pattern_upload(PATTERN_COMPASS, 1, picture);
    blank();
    for (i = 0; i < 16; ++i)
        if (i != 5 && i != 6 && i != 9 && i != 10)
            dot(i & 3, i >> 2, PIXEL_STICK);
    sp_spr_4bpp_pattern_upload(PATTERN_COMPASS + 1, 1, picture);

    for (n = 0; n < 8; ++n) {
        sight_make(n >> 1, n & 1);
        sp_spr_4bpp_pattern_upload(PATTERN_SIGHTS + n, 1, picture);
    }

    /* The view and the panel, nothing over the border. */
    sp_spr_clip_set(0, 255, 0, 191);
    for (i = 3; i < SPRITES * 5; i += 5)
        sprite_bytes[i] = 0x40;
    anew = 1;
}

void scope_enter(void)
{
    anew = 1;
}

blip_t *blip_to;

static void blips_find(void)
{
    const ship_t *s = ships;
    blip_t *b = blips;
    uint8_t n, kind, slice;

    for (n = SLOTS; n; --n, ++s, ++b) {
        b->shows = 0;
        if (!s->energy)
            continue;
        blip_to = b;
        if (!blip_scale(s))
            continue;
        b->shows = 1;
        kind = s->kind;
        if (kind & KIND_MISSILE)
            slice = KIND_ROCKET << 4;
        else if (s->role & ROLE_HOSTILE)
            slice = KIND_HOSTILE << 4;
        else if (kind & KIND_STATION)
            slice = KIND_BASE << 4;
        else if (kind & KIND_SCOOP)
            slice = KIND_CARGO << 4;
        else
            slice = KIND_OTHER << 4;
        b->slice = slice;
    }
}

static uint8_t *put;

/* One sprite. y can be above or below the screen. */
static void sprite(uint8_t x, uint8_t y, uint8_t pattern, uint8_t bits)
{
    put[0] = AT_X(x);
    put[1] = y;
    put[2] = bits | (x >= 256 - 32);
    put[3] = 0xC0 | pattern >> 1;
    put[4] = pattern & 1 ? 0xC0 : 0x80;
}

static void hide(void)
{
    put[3] = 0x40;
}

/* Rounds a * b / 256 to a byte; a is signed. */
static int8_t part_of(int8_t a, uint8_t b)
{
    uint8_t v = a < 0 ? -a : a;

    v = (uint8_t)(((uint16_t)v * b + 128) >> 8);
    return a < 0 ? -(int8_t)v : (int8_t)v;
}

static int8_t rate_now(uint16_t rate, uint8_t part)
{
    uint8_t v = (uint8_t)(rate >> 8);
    int8_t r = ((v & 0x7F) * part) >> 3;

    return v & 0x80 ? -r : r;
}

const blip_t *blip_first = blips_room;
int8_t turn_x, turn_y, turn_z;

static void scanner_draw(uint8_t moved)
{
    static int8_t last_roll, last_pitch;
    uint8_t part = pass_part(pass_step);
    int8_t roll, pitch;

    /* In a pass: x less y * roll / 128, y plus x * roll / 128 and
     * z * pitch / 256, z less y * pitch / 256, each in its own scale. */
    roll = rate_now(rate_roll, part);
    pitch = rate_now(rate_pitch, part);
    if (!moved && roll == last_roll && pitch == last_pitch)
        return;
    last_roll = roll;
    last_pitch = pitch;
    turn_z = pitch;
    turn_x = part_of(roll, 154);
    turn_y = part_of(roll, 213);
    scanner_place();
}

static int8_t compass_place(uint8_t v)
{
    return v & 0x80 ? -(int8_t)(v & 0x7F) : (int8_t)v;
}

/* Moves by one pixel for each picture. */
static int8_t towards(int8_t from, int8_t to)
{
    return from < to ? from + 1 : from > to ? from - 1 : from;
}

static void compass_draw(void)
{
    int8_t x = compass_place(compass[0]), y = compass_place(compass[1]);

    if (!anew) {
        x = towards(compass_x, x);
        y = towards(compass_y, y);
        if (x == compass_x && y == compass_y && compass[2] == compass_is_behind)
            return;
    }
    compass_is_behind = compass[2];
    compass_x = x;
    compass_y = y;
    put = sprite_bytes + FIRST_COMPASS * 5;
    sprite(178 + x, AT_PANEL(17) - y, compass[2] ? PATTERN_COMPASS + 1 : PATTERN_COMPASS,
        IN_COMPASS);
}

static void sights_draw(void)
{
    uint8_t laser = view < 4 && !dead ? cmdr.laser[view] : 0, pattern, n;

    if (!anew && laser == last_laser)
        return;
    last_laser = laser;
    put = sprite_bytes + FIRST_SIGHT * 5;
    if (!laser || laser > 4) {
        for (n = 4; n; --n, put += 5)
            hide();
        return;
    }
    pattern = PATTERN_SIGHTS - 2 + laser * 2;
    /* A mirrored picture ends at its column 15. */
    sprite((uint8_t)(SIGHT_X + 8), SIGHT_Y - 3, pattern, IN_SIGHTS);
    put += 5;
    sprite(SIGHT_X - 8 - 15, SIGHT_Y - 3, pattern, IN_SIGHTS | SP_SPR_XMIRROR);
    put += 5;
    ++pattern;
    sprite(SIGHT_X - 3, SIGHT_Y + 8, pattern, IN_SIGHTS);
    put += 5;
    sprite(SIGHT_X - 3, SIGHT_Y - 8 - 15, pattern, IN_SIGHTS | SP_SPR_YMIRROR);
}

void scope_draw(void)
{
    uint8_t step = pass_step, moved = 0;

    if (anew || pass_count != last_pass || step < last_step) {
        blips_find();
        last_pass = pass_count;
        moved = 1;
    }
    last_step = step;
    scanner_draw(moved);
    compass_draw();
    sights_draw();
    anew = 0;
}
