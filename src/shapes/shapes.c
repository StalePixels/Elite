/* Page 43: makes the view's own form of each ship from the original's: faces with their
 * corners in order, normals, marks, spikes. Once, at the start.
 *
 * The original has edges, each with two faces. The edges of a face make a ring.
 * An edge with a loose end is no part of the ring: it is a spike, a barrel or
 * the side of a fin. An edge with the same face twice is a mark on that face,
 * and marks that make a ring are a small polygon. geom.asm has the format.
 */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "game/orig.h"
#include "game/pages.h"
#include "view/view.h"
#include "shapes/shapes.h"

#define TYPES 19
#define TABLE 0x6180
#define TYPE_MISSILE 2
#define TYPE_PLATE 4
#define TYPE_ASP 14
#define TYPE_THARGON 19
#define NO_FACE 15

/* While the ships are made, their page is in MMU 0 and the original's data of
 * one ship in MMU 2. */
typedef struct { uint8_t v[3], sign, faces[2]; } vert_t;    /* as in the original */
typedef struct { uint8_t seen, a, b, faces; } edge_t;
typedef struct { uint8_t v[3], sign; } norm_t;
#define RAW ((uint8_t *)0x4000)
#define VERT ((vert_t *)0x4100)
#define EDGE ((edge_t *)0x4300)
#define NORM ((norm_t *)0x4500)

/* The material of each face. A hull has two or three, so that its parts show. */
enum {
    STONE_L, STONE_D, WHITE, RED, YELLOW, STEEL, GREEN_D, ORANGE, RUST, BROWN,
    DUST, BLUE, SILVER, TEAL, SAND, CRIMSON, IRON, GOLD, VIOLET, SLATE, NAVY,
    SKY, ROSE, PLUM, LIME, MOSS, AMBER, OLIVE
};
static const uint8_t material[TYPES][14] = {
    { STONE_L, STONE_D, STONE_D, STONE_D, STONE_D, STONE_L, STONE_L, STONE_L,
      STONE_L, STONE_D, STONE_D, STONE_D, STONE_D, STONE_L },
    { RED, RED, RED, RED, WHITE, WHITE, WHITE, WHITE, IRON },
    { YELLOW, ORANGE, YELLOW, YELLOW },
    { STEEL },
    { ORANGE, GREEN_D, GREEN_D, GREEN_D, GREEN_D, GREEN_D, ORANGE },
    { RUST, BROWN, RUST, BROWN },
    { BROWN, RUST, SAND, BROWN, SAND, RUST, SAND, RUST, BROWN, SAND, RUST,
      BROWN, SAND, BROWN },
    { DUST, SLATE, STONE_D, DUST, STONE_D, SLATE, STONE_D, SLATE, DUST, STONE_D,
      SLATE, DUST, STONE_D, DUST },
    { SILVER, BLUE, BLUE, BLUE, BLUE, SILVER, IRON },
    { SILVER, TEAL, TEAL, SILVER, SILVER, TEAL, TEAL, SILVER, SILVER, IRON,
      TEAL, SLATE, TEAL },
    { SAND, SAND, OLIVE, OLIVE, GOLD, GOLD, OLIVE, OLIVE, SAND, SAND, OLIVE,
      OLIVE, IRON },
    { SLATE, SLATE, VIOLET, VIOLET, VIOLET, VIOLET, SLATE, SLATE, SLATE, SLATE,
      VIOLET, VIOLET, IRON },
    { SLATE, CRIMSON, CRIMSON, SLATE, SLATE, CRIMSON, CRIMSON, SLATE, SLATE,
      IRON, CRIMSON, SLATE, CRIMSON },
    { NAVY, NAVY, NAVY, SKY, SKY, SKY, SKY, NAVY, NAVY, SILVER, SILVER, IRON },
    { ROSE, PLUM, PLUM, IRON, PLUM, PLUM, ROSE, ROSE, ROSE, PLUM },
    { LIME, MOSS, LIME, MOSS, PLUM, LIME, MOSS, LIME, MOSS, PLUM },
    { AMBER, ORANGE, ORANGE, IRON, RUST, RUST, RUST },
    { OLIVE, MOSS, OLIVE, MOSS, IRON, IRON },
    { PLUM, LIME, MOSS, IRON, MOSS, LIME, LIME }
};
/* The colour of the marks on a face: engines glow, windows are glass. */
static const uint8_t mark_face[] = {    /* type, face, colour */
    1, 0, INK_PLANET, 9, 6, INK_FIRE + 1, 10, 9, INK_FIRE + 2,
    11, 8, HULL(OLIVE), 11, 9, HULL(OLIVE), 11, 10, HULL(IRON),
    11, 11, HULL(IRON), 12, 8, HULL(VIOLET), 12, 9, HULL(VIOLET),
    12, 10, HULL(IRON), 12, 11, HULL(IRON), 13, 9, INK_FIRE + 1,
    14, 11, INK_FIRE + 3, 15, 0, INK_GLASS, 15, 9, HULL(IRON),
    16, 9, INK_FIRE + 1, 17, 3, INK_FIRE + 2, 18, 0, INK_GLASS,
    18, 3, INK_GLASS, 18, 4, INK_FIRE + 1, 18, 5, INK_FIRE + 1, 0
};
/* Spikes and barrels, by type. */
static const uint8_t spike[] = {
    2, HULL(RED), 10, HULL(SILVER) + 2, 13, HULL(SILVER) + 2,
    14, HULL(SILVER) + 2, 18, HULL(OLIVE) + 3, 0
};

static uint8_t *out;            /* the next free byte of the ships' page */
static uint8_t type, edges, ring[17], ring_n;
static uint8_t used[40];        /* edges: 1 in a ring, 2 has a loose end, 3 done */
static uint8_t number[32];      /* the new number of each vertex */
static uint8_t normal[3];       /* of the last ring, biased */
static int16_t distance;

static int16_t part(const uint8_t *v, uint8_t axis)
{
    int16_t c = v[axis];

    return (v[3] << axis) & 0x80 ? -c : c;
}

/* The whole square root. */
static uint16_t root(uint32_t n)
{
    uint32_t bit = 0x40000000, r = 0;

    while (bit) {
        if (n >= r + bit) {
            n -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return (uint16_t)r;
}

static uint8_t face_a(uint8_t e) { return EDGE[e].faces & 15; }
static uint8_t face_b(uint8_t e) { return EDGE[e].faces >> 4; }

static uint8_t on_face(uint8_t e, uint8_t f, uint8_t mark)
{
    uint8_t a = face_a(e), b = face_b(e);

    return mark ? a == f && b == f : a != b && (a == f || b == f);
}

/* Marks with 2 each edge of face f that has an end where no other edge of f is,
 * again and again until none is left. */
static void loose_ends(uint8_t f)
{
    uint8_t count[32], e, again;

    do {
        again = 0;
        memset(count, 0, sizeof count);
        for (e = 0; e != edges; ++e)
            if (used[e] != 2 && on_face(e, f, 0)) {
                ++count[EDGE[e].a];
                ++count[EDGE[e].b];
            }
        for (e = 0; e != edges; ++e)
            if (used[e] != 2 && on_face(e, f, 0)
                && (count[EDGE[e].a] == 1 || count[EDGE[e].b] == 1)) {
                used[e] = 2;
                again = 1;
            }
    } while (again);
}

/* The next ring of the edges of face f, in `ring`. An open row of edges is one
 * too. 0 when there is none. */
static uint8_t next_ring(uint8_t f, uint8_t mark)
{
    uint8_t e, end, found;

    ring_n = 0;
    for (e = 0; e != edges; ++e)
        if (!used[e] && on_face(e, f, mark))
            break;
    if (e == edges)
        return 0;
    used[e] = 1;
    ring[0] = EDGE[e].a;
    ring[1] = end = EDGE[e].b;
    ring_n = 2;
    do {
        found = 0;
        for (e = 0; e != edges; ++e) {
            if (used[e] || !on_face(e, f, mark))
                continue;
            if (EDGE[e].a == end)
                end = EDGE[e].b;
            else if (EDGE[e].b == end)
                end = EDGE[e].a;
            else
                continue;
            used[e] = 1;
            if (end == ring[0])
                return ring_n;
            ring[ring_n++] = end;
            found = 1;
            break;
        }
    } while (found);
    return ring_n;
}

static void turn_ring(void)
{
    uint8_t i = 0, j = ring_n - 1, t;

    while (i < j) {
        t = ring[i];
        ring[i++] = ring[j];
        ring[j--] = t;
    }
}

/* Normal and distance of the ring. With `out_of` it is turned to agree with
 * that normal of the original. */
static void ring_plane(const uint8_t *out_of)
{
    int32_t n[3], big;
    int16_t s[3], d;
    uint16_t size;
    uint8_t i, k, a, b;
    const uint8_t *p, *q;

    n[0] = n[1] = n[2] = 0;
    for (i = 0; i != ring_n; ++i) {
        p = VERT[ring[i]].v;
        q = VERT[ring[i + 1 == ring_n ? 0 : i + 1]].v;
        for (k = 0; k != 3; ++k) {
            a = k == 2 ? 0 : k + 1;
            b = a == 2 ? 0 : a + 1;
            n[k] += (int32_t)part(p, a) * part(q, b) - (int32_t)part(p, b) * part(q, a);
        }
    }
    do {
        big = 0;
        for (k = 0; k != 3; ++k)
            if ((n[k] < 0 ? -n[k] : n[k]) > big)
                big = n[k] < 0 ? -n[k] : n[k];
        if (big > 16000)
            for (k = 0; k != 3; ++k)
                n[k] /= 2;
    } while (big > 16000);
    size = root((uint32_t)(n[0] * n[0]) + (uint32_t)(n[1] * n[1]) + (uint32_t)(n[2] * n[2]));
    if (!size)
        size = 1;
    big = 0;
    for (k = 0; k != 3; ++k) {
        s[k] = (int16_t)((n[k] * 254 / (int16_t)size + (n[k] < 0 ? -1 : 1)) / 2);
        if (out_of)
            big += (int32_t)s[k] * part(out_of, k);
    }
    if (big < 0) {
        turn_ring();
        for (k = 0; k != 3; ++k)
            s[k] = -s[k];
    }
    d = 0;
    for (k = 0; k != 3; ++k) {
        big = 0;
        for (i = 0; i != ring_n; ++i)
            big += part(VERT[ring[i]].v, k);
        d += (int16_t)(big * s[k] / ring_n);
        normal[k] = (uint8_t)(s[k] + 128);
    }
    distance = d - d / 128;
}

static void put_corners(void)
{
    uint8_t i;

    for (i = 0; i != ring_n; ++i)
        *out++ = number[ring[i]] * 4;
}

/* A face record of the ring. */
static void put_face(uint8_t colour, uint8_t id)
{
    *out++ = ring_n;
    *out++ = normal[0];
    *out++ = normal[1];
    *out++ = normal[2];
    *(int16_t *)out = distance;
    out += 2;
    *(uint16_t *)out = 49152U - 128U * ((uint16_t)normal[0] + normal[1] + normal[2]);
    out += 2;
    *out++ = colour;
    *out++ = id;
    *out++ = 0;
    *out++ = 12 + ring_n;
    put_corners();
}

/* The other side of the same ring. */
static void turn_face(void)
{
    uint8_t k;

    turn_ring();
    for (k = 0; k != 3; ++k)
        normal[k] = -normal[k];
    distance = -distance;
}

/* The marks of face f, after its record. Returns how many. */
static uint8_t put_marks(uint8_t f)
{
    const uint8_t *m;
    uint8_t colour = HULL(IRON), seen = 0, e, n = 0;

    for (m = mark_face; *m; m += 3)
        if (m[0] == type && m[1] == f)
            colour = m[2];
    for (e = 0; e != edges; ++e)
        if (on_face(e, f, 1) && EDGE[e].seen > seen)
            seen = EDGE[e].seen;
    seen &= 31;
    if (seen < 12)              /* small ones only when near */
        seen >>= 1;
    while (next_ring(f, 1)) {
        if (ring_n > 2)
            ring_plane(NORM[f].v);
        *out++ = 4 + ring_n;
        *out++ = ring_n;
        *out++ = colour;
        *out++ = seen;
        put_corners();
        ++n;
    }
    return n;
}

/* The triangle from corner i of the 4 in `whole` on. Returns if the fourth
 * corner is not above it. */
static uint8_t whole[4];
static uint8_t triangle(uint8_t i, uint8_t f)
{
    const uint8_t *fourth = VERT[whole[(i + 3) & 3]].v, *first = VERT[whole[i & 3]].v;
    uint8_t k;
    int32_t h = 0;

    ring_n = 3;
    for (k = 0; k != 3; ++k)
        ring[k] = whole[(i + k) & 3];
    ring_plane(NORM[f].v);
    for (k = 0; k != 3; ++k)
        h += (int32_t)((int16_t)normal[k] - 128) * (part(fourth, k) - part(first, k));
    return h <= 0;
}

/* A bent face of 4 corners: puts the first of its two triangles, cut along the
 * fold that makes the hull bulge, and leaves the other one in the ring. */
static void split(uint8_t colour, uint8_t f)
{
    uint8_t i = 1;

    memcpy(whole, ring, 4);
    if (!triangle(1, f)) {
        i = 0;
        triangle(0, f);
    }
    put_face(colour, f);
    triangle(i + 2, f);
}

static void make_ship(void)
{
    shape_t *head = (shape_t *)out;
    uint16_t from = LIST->from[type];
    uint8_t faces, vertices, f, e, i, k, *face, colour;
    uint32_t depth = 0, n;
    int16_t c, most = 0;
    const uint8_t *m;

    orig_copy(RAW, from, 23);
    vertices = RAW[3];
    edges = RAW[4];
    faces = RAW[5];
    orig_copy(VERT, from + *(uint16_t *)(RAW + 12), vertices * 6);
    orig_copy(EDGE, from + *(uint16_t *)(RAW + 14), edges * 4);
    if (*(uint16_t *)(RAW + 16))
        orig_copy(NORM, from + *(uint16_t *)(RAW + 16), faces * 4);
    else
        faces = 0;
    if (type == TYPE_THARGON)   /* this edge names face 1, and is one of face 2 */
        for (e = 0; e != edges; ++e)
            if (EDGE[e].a == 6 && EDGE[e].b == 7)
                EDGE[e].faces = 2 | (EDGE[e].faces & 0xF0);
    LIST->top[type] = RAW[6];
    out += sizeof(shape_t);
    head->dot = RAW[11];
    head->dot_colour = HULL(material[type - 1][0]) + 3;
    memset(used, 0, sizeof used);

    /* the corners: first those of the hull, then those of marks only */
    memset(number, 255, sizeof number);
    k = 0;
    for (i = 0; i != 2; ++i) {
        for (e = 0; e != edges; ++e)
            if (i || face_a(e) != face_b(e) || face_a(e) == NO_FACE) {
                if (number[EDGE[e].a] == 255)
                    number[EDGE[e].a] = k++;
                if (number[EDGE[e].b] == 255)
                    number[EDGE[e].b] = k++;
            }
        if (!i)
            head->vertices = k;
    }
    head->all = k;
    head->gun = number[RAW[20]];
    for (i = 0; i != vertices; ++i) {
        n = 0;
        for (e = 0; e != 3; ++e) {
            c = part(VERT[i].v, e);
            n += (int32_t)c * c;
            if (c < 0)
                c = -c;
            if (c > most)
                most = c;
        }
        if (n > depth)
            depth = n;
    }
    head->radius = root(depth) + 1;
    head->scale = most > 128;
    head->vertices_at = (uint16_t)out;
    for (i = 0; i != k; ++i) {
        for (e = 0; number[e] != i; ++e)
            ;
        c = 0;
        for (f = 0; f != 3; ++f) {
            most = part(VERT[e].v, f);
            if (head->scale)
                most /= 2;
            if (most > 127)
                most = 127;
            most += 128;
            *out++ = (uint8_t)most;
            c += most;
        }
        *(int16_t *)out = -128 * c;
        out += 2;
    }

    head->faces_at = (uint16_t)out;
    head->faces = 0;
    if (!faces) {
        next_ring(NO_FACE, 1);
        ring_plane(0);
        put_face(HULL(material[type - 1][0]), 0);
        turn_face();
        put_face(HULL(material[type - 1][0]), 0);
        head->faces = 2;
    }
    for (f = 0; f != faces; ++f)
        loose_ends(f);
    for (f = 0; f != faces; ++f) {
        for (e = 0; e != edges; ++e)
            if (used[e] == 1)   /* an edge is in the rings of two faces */
                used[e] = 0;
        if (next_ring(f, 0) < 3)
            continue;
        colour = HULL(material[type - 1][f]);
        if (type == TYPE_ASP && (f == 5 || f == 6)) {
            split(colour, f);
            ++head->faces;
        } else {
            ring_plane(NORM[f].v);
        }
        face = out;
        put_face(colour, f);
        ++head->faces;
        face[10] = put_marks(f);
        face[11] = (uint8_t)(out - face);
    }

    head->extras_at = (uint16_t)out;
    head->extras = 0;
    colour = HULL(STEEL);
    for (m = spike; *m; m += 2)
        if (*m == type)
            colour = m[1];
    for (e = 0; e != edges; ++e) {
        if (used[e] != 2)
            continue;
        ring_n = 2;
        ring[0] = EDGE[e].a;
        ring[1] = EDGE[e].b;
        k = e;
        for (i = e + 1; i != edges; ++i) {
            if (used[i] != 2)
                continue;
            /* two loose edges with one end in common: a fin */
            if (EDGE[i].a == ring[0] || EDGE[i].a == ring[1])
                ring[2] = EDGE[i].b;
            else if (EDGE[i].b == ring[0] || EDGE[i].b == ring[1])
                ring[2] = EDGE[i].a;
            else
                continue;
            ring_n = 3;
            used[i] = 3;
            if (face_a(i) + face_b(i) < face_a(e) + face_b(e))
                k = i;          /* it hangs on the edge between these two */
            break;
        }
        if (ring_n == 3)
            ring_plane(0);
        *out++ = face_a(k);
        *out++ = face_b(k);
        put_face(colour, 0);
        ++head->extras;
        if (ring_n == 3) {
            turn_face();
            *out++ = face_a(k);
            *out++ = face_b(k);
            put_face(colour, 0);
            ++head->extras;
        }
    }
}

/* 2 ^ 22 / z for 256 values of z, and the shift that brings a high byte to 0x40
 * or more. In MMU 1. */
static void make_tables(void)
{
    uint16_t i;
    uint8_t *part = (uint8_t *)0x2700, *shift = (uint8_t *)0x2800, n;

    for (i = 0; i != 256; ++i) {
        n = (uint8_t)((0x400000 + 0x2010) / (0x4020 + 64 * i));
        part[i] = n ? n : 255;  /* the first is 256 */
        for (n = 0; n != 7 && !((i << n) & 0xC0); ++n)
            ;
        shift[i] = n;
    }
}

void *shapes_make(void)
{
    uint8_t slot0 = ZXN_READ_REG(REG_MMU0), slot1 = ZXN_READ_REG(REG_MMU1),
        slot2 = ZXN_READ_REG(REG_MMU2);

    ZXN_WRITE_MMU0(SHAPES_PAGE);
    ZXN_WRITE_MMU1(VIEW_TABLES_PAGE);
    ZXN_WRITE_MMU2(SHAPES_PAGE + 1);
    make_tables();
    out = (uint8_t *)sizeof(shape_list_t);
    for (type = 1; type <= TYPES; ++type) {
        LIST->from[type] = orig_word(TABLE + 4 * (type - 1) + 1);
        LIST->at[type] = (uint16_t)out;
        make_ship();
    }
    ZXN_WRITE_MMU0(slot0);
    ZXN_WRITE_MMU1(slot1);
    ZXN_WRITE_MMU2(slot2);
    return 0;
}
