/* Motion. motion.h says what one pass does, for the view. */
#include "flight/inner.h"

#define FLIP 0x80
#define HIGH(w) HI(w)

#ifndef __SDCC                  /* fast.asm */

/* to += from * rate / 256. All have a sign. When the sum changes its sign and
 * its low 16 bits are 0, the original is off by 0x10000, and so is this.
 * Gives 1 when a sum of two sizes went over the low 16 bits. */
uint8_t shear(coord_t *to, const coord_t *from, uint8_t rate)
{
    uint8_t sign = (from->hi ^ rate) & 0x80, high, low, size;
    uint16_t mid, t;

    rate &= 0x7F;
    if (!rate)
        return 0;
    t = mul8((uint8_t)(from->lo >> 8), rate);
    mid = t >> 8;
    if (from->hi & 0x7F)
        mid += mul8(from->hi & 0x7F, rate);
    low = mul8_high((uint8_t)from->lo, rate);
    t = (uint8_t)t + (uint16_t)low;
    if (t & 0x100)
        ++mid;
    high = (uint8_t)(mid >> 8);
    t = (uint16_t)(mid << 8) | (uint8_t)t;

    size = to->hi & 0x7F;
    if (!((to->hi ^ sign) & 0x80)) {
        to->lo += t;
        low = to->lo < t;
        to->hi = (uint8_t)((sign | (high & 0x7F)) + size) + low;
        return low;
    }
    if (to->lo < t)
        ++high;
    to->lo -= t;
    if (size >= high) {
        to->hi = (sign ^ FLIP) | (size - high);
        return 0;
    }
    to->lo = -to->lo;
    to->hi = sign | ((uint8_t)(high - size - 1) & 0x7F);
    return 0;
}

#endif

/* What our turn and our speed do to a position. */
void turn_about_us(coord_t *p)
{
    uint8_t twice = (my_roll & 0x80) | (uint8_t)((my_roll << 1) & 0x7E);
    uint8_t step;
    uint16_t z;

    shear(p + 2, p + 1, my_pitch ^ FLIP);
    /* A fault of the original: the carry of x is a part of the next rate. */
    twice |= shear(p, p + 1, twice ^ FLIP);
    shear(p + 1, p, twice);
    shear(p + 1, p + 2, my_pitch);

    p += 2;
    step = (uint8_t)((my_speed + 1) << 1);
    if (p->hi & 0x80) {
        z = p->lo;
        p->lo += step;
        if (p->lo < z && !(++p->hi & 0x80)) {
            p->hi = 0x7F;
            p->lo = 0xFF00 | (uint8_t)-(uint8_t)p->lo;
        }
        return;
    }
    z = p->lo;
    p->lo -= step;
    if (p->lo > z) {
        if (p->hi)
            --p->hi;
        else {
            p->hi = 0x80;
            p->lo = (uint8_t)-(uint8_t)p->lo;
        }
    }
}

#define SET_HIGH(w, v) (HI(w) = (v))

#ifndef __SDCC                  /* fast.asm */

/* A turn in small steps: z and y by `half`, x and y by `roll`. */
static void turn_three(uint8_t *x, uint8_t *y, uint8_t *z, uint8_t roll, uint8_t half)
{
    if (half & 0x7F)
        *z = sm_turn(*z, *y, half ^ FLIP);
    if (roll & 0x7F) {
        *x = sm_turn(*x, *y, roll ^ FLIP);
        *y = sm_turn(*y, *x, roll);
    }
    if (half & 0x7F)
        *y = sm_turn(*y, *z, half);
}

/* Our turn, for nose, roof and side of a ship. */
void turn_directions(uint16_t *v, uint8_t roll, uint8_t half)
{
    uint8_t i;

    for (i = 3; i; --i, v += 3)
        turn_three(&HI(v[0]), &HI(v[1]), &HI(v[2]), roll, half);
}

/* A ship's own turn: the same for its three axes. */
void turn_own(uint16_t *nose, uint8_t roll, uint8_t pitch)
{
    uint8_t i;

    for (i = 3; i; --i, ++nose)
        turn_three(&HI(nose[6]), &HI(nose[3]), &HI(nose[0]), roll, pitch);
}

#endif

/* The rate of a turn, and one pass less to do. */
static uint8_t turn_count(uint8_t *count, uint8_t rate)
{
    if (!(*count & 0x80)) {
        if (!(*count & 0x0F))
            return 0;
        --*count;
    }
    return *count & 0x40 ? rate | 0x80 : rate;
}

#ifndef __SDCC                  /* fast.asm */

/* Along the nose, by nose * speed / 64 rounded up. Only 6 bits of the speed
 * count. The original adds a half, a quarter and so on of the word, and each
 * loses its fraction: a word that ends with 0xFF then lacks 1 for each bit of
 * the speed. A carry out of the low 16 bits is lost, as in the original. */
void ship_advance(ship_t *s)
{
    coord_t *p = s->pos;
    uint16_t *v = s->nose, was, moved;
    uint8_t speed = s->speed & 0x3F, i, step, sign, bits = 255;

    if (!speed)
        return;
    for (i = speed; i; i >>= 1)
        bits -= i & 1;
    for (i = 3; i; --i, ++p, ++v) {
        sign = HI(*v);
        moved = MUL(sign & 0x7F, speed);
        if (LO(*v))
            moved = ((moved + speed) << 2) + bits;
        else
            moved = (moved << 2) + 255;
        step = (uint8_t)(moved >> 8);
        sign &= 0x80;
        if (!((p->hi ^ sign) & 0x80)) {
            p->lo += step;
            continue;
        }
        was = p->lo;
        p->lo -= step;
        if (p->lo > was) {
            p->lo = -p->lo;
            p->hi = sign;
        }
    }
}

#endif

uint8_t ship_move(ship_t *s)
{
    uint8_t roll, pitch, half;

    turn_about_us(s->pos);
    if (((s->pos[0].hi | s->pos[1].hi | s->pos[2].hi) & 0x7F)
        || (!(s->kind & KIND_STATION) && HI(s->pos[2].lo) >= 0x60)) {
        s->energy = 0;
        ship_gone(s);
        return 0;
    }

    half = (my_pitch & 0x80) | ((my_pitch & 0x7F) >> 1);
    if ((half | my_roll) & 0x7F)
        turn_directions(s->nose, my_roll, half);
    roll = turn_count(&s->roll, 0x0C);
    pitch = turn_count(&s->pitch, 0x08);
    if (roll | pitch)
        turn_own(s->nose, roll, pitch);

    if (s->accel) {
        uint8_t v = (uint8_t)s->accel + s->speed, top;

        if (v & 0x80)
            v = 0;
        else {
            top = head_of[s - ships]->top;
            if (s->role & ROLE_FAST)
                top <<= 2;
            if (v >= top)
                v = top;
        }
        s->speed = v;
    }
    ship_advance(s);
    return 1;
}

#ifndef __SDCC                  /* fast.asm */

#define high8(a, b) ((uint8_t)(mul8(a, b) >> 8))

/* Gives a direction its length of 127 again, near enough. */
void make_length(uint16_t *v)
{
    uint8_t x = HIGH(v[0]) << 1, y = HIGH(v[1]) << 1, z = HIGH(v[2]) << 1, by;

    by = (uint8_t)(MUL(x, x) >> 8);
    by += (uint8_t)(MUL(y, y) >> 8);
    by += (uint8_t)(MUL(z, z) >> 8);
    by = (by >> 2) | (by & 0x80 ? 0xC0 : 0);    /* the sum has a sign here */
    by = (uint8_t)-by ^ 0x80;
    SET_HIGH(v[0], (HIGH(v[0]) & 0x80) | (high8(by, x) & 0x7F));
    SET_HIGH(v[1], (HIGH(v[1]) & 0x80) | (high8(by, y) & 0x7F));
    SET_HIGH(v[2], (HIGH(v[2]) & 0x80) | (high8(by, z) & 0x7F));
}

void ship_square(ship_t *s)
{
    uint8_t off = dot_of(s->nose, s->roof), twice = (uint8_t)(off << 1), i, n;
    uint16_t *v = s->nose;

    for (i = 3; i; --i, ++v) {
        n = HIGH(*v);
        n = sm_add(HIGH(v[3]), off ^ n, mul8_high(twice, (uint8_t)(n << 1)) >> 1);
        SET_HIGH(v[3], n);
    }
}

#endif

void ship_true(ship_t *s)
{
    ship_square(s);
    make_length(s->nose);
    make_length(s->roof);
    make_length(s->side);
}

#ifndef __SDCC                  /* fast.asm */

/* a * d - b * c, of directions, over 127. */
static uint8_t cross(uint8_t a, uint8_t d, uint8_t b, uint8_t c)
{
    uint16_t p = mul8((uint8_t)(b << 1), (uint8_t)(c << 1));
    uint16_t q = mul8((uint8_t)(a << 1), (uint8_t)(d << 1));
    uint8_t sign = (b ^ c ^ 0x80) & 0x80;

    if ((a ^ d ^ b ^ c) & 0x80) {
        p += q;
        if (p < q)
            p = 0xFFFF;
    } else if (p >= q)
        p -= q;
    else {
        p = q - p;
        sign ^= 0x80;
    }
    return sign | (uint8_t)(p >> 9);
}

/* The side is square to nose and roof. The original does this when it draws
 * the ship. */
void side_make(ship_t *s)
{
    uint8_t nx = HIGH(s->nose[0]), ny = HIGH(s->nose[1]), nz = HIGH(s->nose[2]);
    uint8_t rx = HIGH(s->roof[0]), ry = HIGH(s->roof[1]), rz = HIGH(s->roof[2]);

    HI(s->side[0]) = cross(nz, ry, ny, rz);
    HI(s->side[1]) = cross(nx, rz, nz, rx);
    HI(s->side[2]) = cross(ny, rx, nx, ry);
}

#endif
