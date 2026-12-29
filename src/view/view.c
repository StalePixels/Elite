/* The picture of space: rows 0 to 127 of the hidden buffer.
 *
 * Each buffer has a list of what was drawn in it. The next picture in that
 * buffer first takes those things away: boxes, lines and single pixels. When
 * the boxes are nearly as large as the view, all of it is cleared.
 */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "game/pages.h"
#include "game/parts.h"
#include "game/state.h"
#include "view/scene.h"

#define BOXES 13
#define LINES 7
#define PIXELS 88

typedef struct {
    uint8_t boxes, box[BOXES][4];
    uint8_t lines, line[LINES][4];
    uint8_t beams, beam[2][6];
    uint16_t cost;              /* of the boxes: 1 for the time of 16 pixels */
    uint8_t pixels[1 + 2 * PIXELS];     /* a count, then addresses of 2 x 2 */
} drawn_t;
static drawn_t drawn[2];
static drawn_t *old;            /* of the hidden buffer */
uint8_t view_buffer;
static uint8_t slots[4];        /* what MMU 0 to 3 had */

uint8_t eye;
thing_t view_thing;
uint8_t view_parts, view_ahead;
int8_t view_roll, view_pitch;

static void all_dirty(void)
{
    world_hurt[view_buffer] = 3;
    old->boxes = 1;
    old->box[0][0] = old->box[0][1] = 0;
    old->box[0][2] = 255;
    old->box[0][3] = 127;
}

static void open(void)
{
    slots[0] = ZXN_READ_REG(REG_MMU0);
    slots[1] = ZXN_READ_REG(REG_MMU1);
    slots[2] = ZXN_READ_REG(REG_MMU2);
    slots[3] = ZXN_READ_REG(REG_MMU3);
    view_buffer = hidden_bank != L2_BANK_A;
    old = &drawn[view_buffer];
    g_page = hidden_bank * 2;
    map_picture();
    ZXN_WRITE_MMU2(g_page + 2);
    ZXN_WRITE_MMU3(g_page + 3);
    poly_begin();
    map_geometry();
    view_parts = MOVED->parts;
    view_roll = MOVED->roll;
    view_pitch = MOVED->pitch;
    view_ahead = MOVED->ahead;
    map_picture();
}

void thing_get(uint8_t n)
{
    map_geometry();
    memcpy(&view_thing, &MOVED->things[n], sizeof view_thing);
    map_picture();
}

static void close(void)
{
    ZXN_WRITE_MMU0(slots[0]);
    ZXN_WRITE_MMU1(slots[1]);
    ZXN_WRITE_MMU2(slots[2]);
    ZXN_WRITE_MMU3(slots[3]);
}

/* Opens the hidden buffer and takes away what is in it. */
static void open_wiped(void)
{
    uint8_t i;

    open();
    poly_colour = 0;
    if (old->cost > 32768U / 16)
        all_dirty();
    box_list = old->box[0];
    box_count = old->boxes;
    boxes_clear();
    for (i = 0; i != old->lines; ++i) {
        memcpy(poly_xy, old->line[i], 4);
        line_xy();
    }
    for (i = 0; i != old->beams; ++i) {
        memcpy(poly_xy, old->beam[i], 6);
        poly_n = 3;
        poly_fill();
    }
    star_list = old->pixels;
    stars_clear();
    old->boxes = old->lines = old->beams = 0;
    old->cost = 0;
}

void dirty(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    uint8_t *b;

    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;
    if (x1 > 255)
        x1 = 255;
    if (y1 > 127)
        y1 = 127;
    if (x1 < x0 || y1 < y0)
        return;
    world_under(x0, y0, x1, y1);
    if (old->boxes == BOXES) {
        old->cost = 0x7FFF;
        return;
    }
    b = old->box[old->boxes++];
    *b++ = x0;
    *b++ = y0;
    *b++ = x1;
    *b = y1;
    old->cost += (uint16_t)((uint8_t)(y1 - y0) + 1) * (uint16_t)(40 + (x1 - x0)) >> 4;
}

void spot(int16_t x, int16_t y, uint8_t ink, uint8_t large)
{
    uint8_t *p = old->pixels, *at;

    if (x < 0 || x > 254 || y < 0 || y > 126 || *p == PIXELS)
        return;
    at = (uint8_t *)(((uint16_t)y << 8) | (uint8_t)x);
    *(uint8_t **)(p + 1 + 2 * (uint16_t)*p) = at;
    ++*p;
    world_under(x, y, x + 1, y + 1);
    *at = ink;
    if (large) {
        at[1] = ink;
        at[256] = ink;
        at[257] = ink;
    }
}

void black(int16_t x, int16_t y, int16_t r)
{
    uint8_t n = old->boxes;

    dirty(x - r, y - r, x + r, y + r);
    if (old->boxes == n)
        return;
    old->boxes = n;             /* not one for the next time */
    box_list = old->box[n];
    box_count = 1;
    poly_colour = 0;
    boxes_clear();
}

static void edges_of(const disc_t *d, uint8_t page)
{
    int16_t a = d->y - d->r, b = d->y + d->r;

    if (a < disc_first)
        a = disc_first;
    if (b > disc_last)
        b = disc_last;
    disc_x = d->x;
    disc_r = d->r;
    disc_page = page;
    disc_top = a;
    disc_up = disc_down = disc_up_dy = disc_down_dy = 0;
    if (b < a) {                /* it has no row: the table stays empty */
        disc_near = disc_far = 0;
    } else if (b <= d->y) {
        disc_up = b - a + 1;
        disc_near = d->y - b;
        disc_far = d->y - a;
        disc_up_dy = b - a;
    } else if (a > d->y) {
        disc_down = b - a + 1;
        disc_near = a - d->y;
        disc_far = b - d->y;
    } else {
        disc_up = disc_up_dy = d->y - a;
        ++disc_up;
        disc_down = b - d->y;
        disc_down_dy = 1;
        disc_near = 0;
        disc_far = disc_up_dy > disc_down ? disc_up_dy : disc_down;
    }
    disc_edges();
}

void discs(const disc_t *d, uint8_t n)
{
    int16_t a = d->y - d->r, b = d->y + d->r;

    if (a > 127 || b < 0 || d->r < 1)
        return;
    disc_first = a < 0 ? 0 : a;
    disc_last = b > 127 ? 127 : b;
    edges_of(d, 0);
    for (; --n && d[1].r > 0; ++d) {
        edges_of(d + 1, 1);
        poly_colour = d->ink;
        disc_ring();
    }
    poly_colour = d->ink;
    disc_rows();
}

/* The axes of each view: x comes from this axis of space, z from that one. */
static const struct { uint8_t x, x_back, z, z_back; } views[4] = {
    { 0, 0, 2, 0 }, { 0, 1, 2, 1 }, { 2, 0, 0, 1 }, { 2, 1, 0, 0 }
};

/* m_words as this view sees it. */
int16_t seen_x(void)
{
    int16_t v = m_words[views[eye].x];

    return views[eye].x_back ? -v : v;
}
int16_t seen_z(void)
{
    int16_t v = m_words[views[eye].z];

    return views[eye].z_back ? -v : v;
}

/* --- Ships -------------------------------------------------------------------- */

static void row_of(uint8_t *to, uint8_t axis, uint8_t back)
{
    const int8_t *a = m_axes + axis;
    int8_t v;

    v = a[6];
    *to++ = 128 + (back ? -v : v);
    v = a[3];
    *to++ = 128 + (back ? -v : v);
    v = a[0];
    *to = 128 + (back ? -v : v);
}

int16_t size16(int16_t v) __z88dk_fastcall
{
    return v < 0 ? -v : v;
}

static void shot(int16_t x, int16_t y)
{
    uint16_t r = star_random();
    uint8_t h = r;

    g_target[0] = x < 0 ? h : -(int16_t)h;
    g_target[1] = y < 0 ? 255 - h : (int16_t)h - 255;
    g_target[2] = 256;
    poly_colour = INK_SHOT;
    gun_draw();
    if (poly_n == 2 && old->lines != LINES)
        memcpy(old->line[old->lines++], poly_xy, 4);
    world_hurt[view_buffer] = 3;     /* a line can cross all of the view */
}

/* The ship of a slot. */
static void ship(uint8_t slot)
{
    shape_t *head;
    int16_t x, y, z, r, most, limit;
    uint8_t dot, scale, gun, colour, fires = ships[slot].flags & SHIP_FIRES;
    int8_t bits;

    thing_get(slot);
    place_words(6);             /* 8 for 1 word */
    x = seen_x();
    y = m_words[1];
    z = seen_z();
    map_geometry();
    head = (shape_t *)LIST->at[view_thing.type];
    r = (head->radius >> 3) + 1;
    dot = head->dot;
    scale = head->scale;
    gun = head->gun;
    colour = head->dot_colour;
    map_picture();
    if (z + r <= 0)
        return;

    /* as many bits of fraction as 14 bits of a corner leave */
    most = size16(x);
    if (size16(y) > most)
        most = size16(y);
    if (size16(z) > most)
        most = size16(z);
    most += r;
    bits = 7 - scale;
    for (limit = 16 << scale; most >= limit; limit <<= 1)
        if (--bits == -3)
            return;
    place_words(3 - bits);
    g_pos[0] = seen_x();
    g_pos[1] = m_words[1];
    g_pos[2] = seen_z();
    r += (r >> 3) + 1;
    if (size16(x) - (z >> 1) > r || size16(y) - (z >> 2) > r) {
        if (fires && z > 0) {
            g_from = g_pos;
            shot(x, y);
        }
        return;
    }
    if ((uint8_t)(z >> 5) >= dot || z >= 0x2000) {
        point_place();
        if (poly_n)
            spot(poly_xy[0], poly_xy[1], colour, 1);
        return;
    }
    g_bits = bits;
    g_ship = (uint16_t)head;
    g_marks = z >> 4 > 33 ? 31 : z >> 4 < 2 ? 0 : (z >> 4) - 1;
    row_of(g_rot, views[eye].x, views[eye].x_back);
    row_of(g_rot + 3, 1, 0);
    row_of(g_rot + 6, views[eye].z, views[eye].z_back);
    ship_draw();
    if (g_box[2] >= g_box[0] && g_box[3] >= g_box[1])
        dirty(g_box[0], g_box[1], g_box[2], g_box[3]);
    if (fires) {
        corner_place(gun);
        g_from = g_corner;
        shot(x, y);
    }
}

static void ships_draw(void)
{
    uint8_t order[SLOTS], n = 0, i, j;
    int16_t depth[SLOTS], z;

    map_geometry();
    for (i = 0; i != SLOTS; ++i) {
        if (!MOVED->things[i].type || (ships[i].flags & (SHIP_HIT | SHIP_BURNS)))
            continue;
        if (cloaked == 1 && (ships[i].kind & KIND_MISSION))
            continue;
        z = (int16_t)(MOVED->things[i].place[views[eye].z] >> 5);
        if (views[eye].z_back)
            z = -z;
        for (j = n++; j && depth[j - 1] < z; --j) {
            depth[j] = depth[j - 1];
            order[j] = order[j - 1];
        }
        depth[j] = z;
        order[j] = i;
    }
    map_picture();
    for (i = 0; i != n; ++i)
        ship(order[i]);
}

/* Our own shot: two beams that meet near the centre. */
static void beam_draw(void)
{
    static const uint8_t inks[4] = { INK_BEAM, INK_FIRE + 3, INK_GLASS, INK_FIRE + 1 };
    uint8_t i, *b;
    uint16_t r;
    uint8_t kind = cmdr.laser[eye];

    if (!firing || !kind)
        return;
    r = star_random();
    poly_colour = inks[(kind - 1) & 3];
    for (i = 0; i != 2; ++i) {
        b = old->beam[i];
        b[0] = 127 + ((uint8_t)r & 3);
        b[1] = 63 + ((uint8_t)(r >> 8) & 3);
        b[2] = i ? 212 : 64;
        b[3] = 127;
        b[4] = i ? 192 : 44;
        b[5] = 127;
        memcpy(poly_xy, b, 6);
        poly_n = 3;
        poly_fill();
    }
    old->beams = 2;
    world_hurt[view_buffer] = 3;
}

/* --- What the loop calls --------------------------------------------------------- */

void *view_setup(void)
{
    shapes_load();
    return view_reset();
}

void *view_reset(void)
{
    old = &drawn[0];
    old->lines = old->beams = old->pixels[0] = 0;
    all_dirty();
    old = &drawn[1];
    old->lines = old->beams = old->pixels[0] = 0;
    all_dirty();
    sky_reset();
    worlds_none();
    motion_call(motion_none);
    return 0;
}

void *view_draw(void)
{
    if (view > VIEW_RIGHT)
        return 0;
    if (view != eye) {
        eye = view;
        sky_reset();
    }
    motion_call(motion_flight);
    open_wiped();
    sky_draw();
    sky_stars();
    ships_draw();
    fire_draw();
    beam_draw();
    close();
    return 0;
}

void *view_ring_draw(void)
{
    open();                     /* it covers all of the view */
    sky_tunnel();
    all_dirty();
    close();
    return 0;
}

void *view_title_draw(void)
{
    eye = VIEW_FRONT;
    motion_call(motion_title);
    open_wiped();
    thing_get(SLOT_OWN);
    if (view_thing.type)
        ship(SLOT_OWN);
    close();
    return 0;
}
