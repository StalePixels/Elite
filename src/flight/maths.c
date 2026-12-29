/* The arithmetic of the rules. The original multiplies with a table of
 * squares, a * b = ((a + b) / 2)^2 - ((a - b) / 2)^2, and both halves lose
 * their fraction. The positions depend on that error, so it is kept here.
 * A sign is bit 7 of a byte or bit 15 of a word, and the rest is the size.
 */
#include "flight/inner.h"

#define HIGH(w) ((uint8_t)((w) >> 8))

#ifndef __SDCC                  /* fast.asm */

uint16_t mul8(uint8_t a, uint8_t b)
{
    uint16_t p = MUL(a, b);

    if ((a ^ b) & 1)
        p -= a < b ? a : b;
    return p;
}

/* The same from the high bytes of the two squares. */
uint8_t mul8_high(uint8_t a, uint8_t b)
{
    uint8_t half = (uint8_t)(((uint16_t)a + b) >> 1);
    uint8_t less = (uint8_t)(a < b ? b - a : a - b) >> 1;

    return (uint8_t)(MUL(half, half) >> 8) - (uint8_t)(MUL(less, less) >> 8);
}

/* v and m with the sign of `sign`. The size stops at 127. */
uint8_t sm_add(uint8_t v, uint8_t sign, uint8_t m)
{
    uint8_t a = v & 0x7F;

    if ((v ^ sign) & 0x80) {
        if (a >= m)
            return (v & 0x80) | (uint8_t)(a - m);
        return (sign & 0x80) | (uint8_t)(m - a);
    }
    a += m;
    if (a & 0x80)
        a = 0x7F;
    return (v & 0x80) | a;
}

/* One half of a small turn: v moves by `by` times the rate, of 128. */
uint8_t sm_turn(uint8_t v, uint8_t by, uint8_t rate)
{
    return sm_add(v, by ^ rate, mul8_high((uint8_t)(by << 1), rate & 0x7F));
}

/* n * 65536 + low * 256, over d. n can be d or more: the result is then what
 * the original's division leaves. */
uint16_t div16(uint16_t n, uint8_t low, uint16_t d)
{
    uint16_t q = 0;
    uint8_t i, out;

    for (i = 16; i; --i) {
        out = (uint8_t)(n >> 15);
        n = (n << 1) | (low >> 7);
        low <<= 1;
        q <<= 1;
        if (out || n >= d) {
            n -= d;
            q |= 1;
        }
    }
    return q;
}

/* n over d, for n / 256 below d. */
uint8_t div8(uint16_t n, uint8_t d)
{
    uint8_t q = 0, i, out;

    for (i = 8; i; --i) {
        out = (uint8_t)(n >> 15);
        n <<= 1;
        q <<= 1;
        if (out || (uint8_t)(n >> 8) >= d) {
            n -= (uint16_t)d << 8;
            q |= 1;
        }
    }
    return q;
}

/* v * 256 / depth, 255 at most. The original makes both words as large as it
 * can, and then divides by the high byte. When v gets too large first, its
 * depth gets a bit 15 that it should not have. */
uint8_t project(uint16_t v, uint16_t depth)
{
    uint8_t i;

    for (i = 8; i; --i) {
        if (depth & 0x8000)
            break;
        if (v & 0x8000) {
            depth |= 0x8000;
            break;
        }
        depth <<= 1;
        v <<= 1;
    }
    if ((uint8_t)(v >> 8) >= (uint8_t)(depth >> 8))
        return 255;
    return div8(v, (uint8_t)(depth >> 8));
}

#endif

/* Three steps to the root of n, times 256. The last guess is not halved. */
static uint16_t root_steps(uint16_t n)
{
    uint16_t guess = 0x8000, add, was;
    uint8_t low = (n & 1) ? 0x80 : 0, i, out;

    n >>= 1;
    for (i = 3; ; ) {
        add = div16(n, low, guess) >> 1;
        was = guess;
        guess += add;
        if (!--i)
            return guess;
        out = guess < was;
        guess = (guess >> 1) | (out ? 0x8000 : 0);
    }
}

uint16_t root(uint16_t n)
{
    if (n >= 0x1000)
        return root_steps(n);
    if (n >= 0x100)
        return root_steps(n << 4) >> 2;
    return root_steps(n << 8) >> 4;
}

/* (a - b) / 2 */
uint16_t sm_less(uint16_t a, uint16_t b)
{
    uint16_t sign = a & 0x8000;

    b ^= 0x8000;
    if ((a ^ b) & 0x8000) {
        a &= 0x7FFF;
        b &= 0x7FFF;
        if (a >= b)
            return ((a - b) >> 1) | sign;
        return ((b - a) >> 1) | (sign ^ 0x8000);
    }
    a = (a & 0x7FFF) + (b & 0x7FFF);
    return (a >> 1) | sign;
}

#ifndef __SDCC                  /* fast.asm */

/* The sum of a term. 255 at most. The size has 8 bits, and the sign is in
 * *sign. */
static uint8_t term_add(uint8_t v, uint8_t *sign, uint8_t m, uint8_t m_sign)
{
    uint8_t r;

    if ((*sign ^ m_sign) & 0x80) {
        if (v >= m)
            return v - m;
        *sign = m_sign;
        return m - v;
    }
    r = v + m;
    return r < v ? 255 : r;
}

/* Minus the product of two directions: 127 when they are opposite. */
uint8_t dot_of(const uint16_t *a, const uint16_t *b)
{
    uint8_t p, q, sign, v;

    p = HIGH(a[2]);
    q = HIGH(b[2]);
    sign = p ^ q ^ 0x80;
    v = mul8_high((uint8_t)(p << 1), (uint8_t)(q << 1));
    p = HIGH(a[1]);
    q = HIGH(b[1]);
    v = term_add(v, &sign, mul8_high((uint8_t)(p << 1), (uint8_t)(q << 1)), p ^ q ^ 0x80);
    p = HIGH(a[0]);
    q = HIGH(b[0]);
    v = term_add(v, &sign, mul8_high((uint8_t)(p << 1), (uint8_t)(q << 1)), p ^ q ^ 0x80);
    return (sign & 0x80) | (v >> 1);
}

#endif

/* The high word of the square of v, which has 15 bits. */
static uint16_t square_high(uint16_t v)
{
    uint8_t h = HIGH(v), l = (uint8_t)v;
    uint16_t cross = mul8(h, l), low;
    uint16_t r = MUL(h, h) + (cross >> 7);

    low = (uint16_t)(cross << 9);
    if ((uint16_t)(low + MUL(l, l)) < low)
        ++r;
    return r;
}

/* Makes v a direction with a length of 0x7FFF, and gives the length it had. */
uint16_t unit(uint16_t *v)
{
    uint16_t length;
    uint8_t i;

    length = root(square_high(v[0] & 0x7FFF) + square_high(v[1] & 0x7FFF)
                  + square_high(v[2] & 0x7FFF));
    for (i = 3; i; --i, ++v)
        *v = (*v & 0x8000) | (div16(*v & 0x7FFF, 0, length) >> 1);
    return length;
}
