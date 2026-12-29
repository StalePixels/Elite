/* What is far away: stars, sun, planet. And the tunnels. */
#include <stdint.h>

#include "game/parts.h"
#include "game/state.h"
#include "flight/flight.h"
#include "view/scene.h"

/* The radius of sun and planet. */
#define WORLD 40960L

void sky_reset(void)
{
    uint8_t i;
    uint16_t r;
    uint8_t *s = stars;

    for (i = 16; i; --i) {
        r = star_random();
        *s++ = 0;
        *s++ = r;
        *s++ = 0;
        *s++ = ((uint8_t)(r >> 8) & 0x7F) - 0x40;
        *s++ = 0;
        *s++ = (uint8_t)star_random() | 0x40;
    }
}

/* Moves and draws the stars. The four views see the same turns of ours as
 * another roll of the picture, and another way up or down. */
void sky_stars(void)
{
    int8_t turn, up;
    uint8_t half = 0, n = view_parts;
    uint8_t s = (view_ahead >> 2) + 1;     /* half of the speed, and 1 */

    switch (eye) {
    case VIEW_FRONT:
        turn = view_roll;
        up = view_pitch;
        break;
    case VIEW_REAR:
        turn = -view_roll;
        up = -view_pitch;
        break;
    case VIEW_LEFT:
        turn = view_pitch;
        up = -2 * view_roll;
        half = 1;
        break;
    default:
        turn = -view_pitch;
        up = 2 * view_roll;
        half = 1;
    }
    star_count = witch ? 4 : 16;
    star_way = eye;
    star_ahead = (uint16_t)(s * n) << 2;
    star_slide = (uint16_t)n << 2;
    star_turn_back = turn < 0;
    star_turn = (uint16_t)((uint8_t)(turn < 0 ? -turn : turn) * n) << (half ? 2 : 3);
    star_shift = (int16_t)up * n * 4;
    if (n)
        stars_move();
    stars_draw();
}

disc_t ball_place;
static uint8_t swell;           /* the least radius for ball_at */

uint8_t ball_at(uint32_t radius)
{
    uint8_t n = place_fit();
    int16_t r, x = seen_x(), y = m_words[1], z = seen_z();

    ball_place.r = 0;
    while (n--)
        radius >>= 1;
    r = radius > 0x3FFF ? 0x3FFF : (int16_t)radius;
    if (z <= r >> 4)
        return 0;
    ball_place.r = screen_of(r, z);
    if (ball_place.r > 500)
        ball_place.r = 500;
    if (ball_place.r < swell)
        ball_place.r = swell;
    r = screen_of(size16(x), z);
    ball_place.x = 128 + (x < 0 ? -r : r);
    r = screen_of(size16(y), z);
    ball_place.y = 64 + (y < 0 ? r : -r);
    r = ball_place.r;
    if (ball_place.x + r < 0 || ball_place.x - r > 255 || ball_place.y + r < 0 || ball_place.y - r > 127)
        ball_place.r = 0;
    return ball_place.r != 0;
}

/* The discs of the sun, one in the other: the part of the radius of 256, and the
 * colour. Those of the planet have their centres nearer to the light, and make
 * a ball. Before them there is room for a black ring. */
static const uint8_t sun_part[4] = { 255, 238, 208, 150 };
static const uint8_t planet_part[4] = { 255, 232, 180, 112 };
static disc_t ring[5];

static uint8_t planet_ink(void)
{
    static const uint8_t kinds[8] = {
        INK_PLANET, INK_PLANET, HULL(13), HULL(9), HULL(25), HULL(18), HULL(14), HULL(5)
    };

    return kinds[(cmdr.here[1] ^ cmdr.here[3]) & 7];
}

/* Sun and planet are large and move a little at a time. So they are not cleared
 * and drawn again: a black ring around the new disc takes away what sticks out
 * of the old one in this buffer. */
static disc_t now[2], was[2][2];
#define RING_MOST 24

void worlds_none(void)
{
    was[0][0].r = was[0][1].r = was[1][0].r = was[1][1].r = 0;
}

uint8_t world_hurt[2];

void world_under(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    const disc_t *d = now;
    uint8_t bit;

    for (bit = 1; bit != 4; bit <<= 1, ++d)
        if (d->r && x1 >= d->x - d->r && x0 <= d->x + d->r
            && y1 >= d->y - d->r && y0 <= d->y + d->r)
            world_hurt[view_buffer] |= bit;
}

static void world_draw(uint8_t n)
{
    disc_t *d = &now[n], *w = &was[view_buffer][n], *o = ring + 1;
    const uint8_t *part = n ? planet_part : sun_part;
    int16_t grow = 0, r = d->r, to;
    uint8_t i, ink = n ? planet_ink() : INK_FIRE;

    if (w->r == r && w->x == d->x && w->y == d->y && !(world_hurt[view_buffer] & (n + 1)))
        return;                 /* it is there, as it must be */
    world_hurt[view_buffer] &= ~(n + 1);
    if (w->r && r) {
        grow = size16(w->x - d->x) + size16(w->y - d->y) + 1;
        if (w->r > r)
            grow += w->r - r;
    }
    *w = *d;
    if (!r)
        return;
    ring[0].x = d->x;
    ring[0].y = d->y;
    ring[0].r = r + grow;
    ring[0].ink = 0;
    for (i = 0; i != 4; ++i, ++o) {
        o->r = i ? (uint16_t)((uint32_t)(uint16_t)r * part[i] >> 8) : r;
        to = n ? r - o->r : 0;
        to = (to >> 1) + (to >> 3);     /* 0.62 to the left and up */
        o->x = d->x - to;
        o->y = d->y - to;
        o->ink = ink++;
        if (!n && i)
            o->ink = INK_FIRE + 1 + i;
    }
    if (r < 4) {
        ring[1].ink += 2;
        ring[2].r = 0;
    } else if (r > 100) {       /* a large one has no dark rim: it takes long */
        ring[1].ink = ring[2].ink;
        ring[2] = ring[3];
        ring[3] = ring[4];
        ring[4].r = 0;
    }
    if (grow)
        discs(ring, 5);
    else
        discs(ring + 1, 4);
}

void sky_draw(void)
{
    uint8_t n, first;
    disc_t *d, *w = was[view_buffer];
    int16_t gap;

    for (n = 0; n != 2; ++n) {
        now[n].r = 0;
        if (witch)
            continue;
        thing_get(THING_SUN + n);
        if (!n && nova_on)
            swell = nova_radius;        /* it explodes */
        if (view_thing.type && ball_at(8 * WORLD))
            now[n] = ball_place;
        swell = 0;
    }
    /* a ring must not cut into the other disc */
    gap = now[0].r + now[1].r + 2 * RING_MOST;
    first = now[0].r && now[1].r && size16(now[0].x - now[1].x) < gap
        && size16(now[0].y - now[1].y) < gap;
    for (n = 0; n != 2; ++n, ++w) {
        d = &now[n];
        if (w->r && (first || !d->r
                || size16(w->x - d->x) + size16(w->y - d->y) + size16(w->r - d->r) > RING_MOST)) {
            black(w->x, w->y, w->r);
            w->r = 0;
        }
    }
    /* the one that looks smaller is farther away: both have the same size */
    first = now[0].r > now[1].r;
    world_draw(first);
    world_draw(first ^ 1);
}

/* A tunnel: rings that come at us. The last one is the far end. */
#define RINGS 12
void sky_tunnel(void)
{
    static const uint8_t wall[2][4] = {
        { HULL(19), HULL(19) + 1, HULL(5) + 1, HULL(19) + 1 },
        { HULL(18), HULL(23) + 1, INK_FIRE, HULL(23) }
    };
    static const int8_t sway[16] = {
        0, 3, 6, 8, 9, 8, 6, 3, 0, -3, -6, -8, -9, -8, -6, -3
    };
    disc_t tube[RINGS], *d = tube;
    uint16_t t = ring_time * (ring_kind ? 3 : 2);
    uint8_t i, step = t & 15, n = (uint8_t)(t >> 4);
    uint16_t r;
    int16_t x = 128, y = 64;

    for (i = 0; i != RINGS; ++i) {
        r = 4096 / (uint16_t)(24 + 16 * i - step);
        if (ring_kind) {        /* the far end sways */
            x = 128 + (int16_t)sway[(ring_time >> 1) & 15] * i / 4;
            y = 64 + (int16_t)sway[((ring_time >> 1) + 4) & 15] * i / 8;
        }
        d->x = x;
        d->y = y;
        d->r = r;
        d->ink = i == RINGS - 1 ? ring_kind ? INK_FIRE + 4 : 0
            : wall[ring_kind ? 1 : 0][(uint8_t)(i + n) & 3];
        ++d;
    }
    discs(tube, RINGS);
}
