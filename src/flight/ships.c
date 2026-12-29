/* New ships: what launches them, and what comes by chance. */
#include <string.h>

#include "flight/inner.h"

head_t heads[TYPES];
ship_t *made;
uint8_t other_ways;

uint8_t slot_find(void)
{
    uint8_t n;
    ship_t *s = ships + 1;

    for (n = 1; n < SLOT_OWN; ++n, ++s)
        if (!s->energy)
            return n;
    return 0;
}

/* A ship at a random place, 0x3200 in front of us, that looks at us. */
void ship_make(uint8_t slot, uint8_t type)
{
    ship_t *s = ships + slot;
    head_t *h = heads + type;
    uint8_t r;

    made = s;
    head_of[slot] = h;
    last_top = h->top;
    memset(s, 0, sizeof(ship_t));
    s->pos[0].lo = s->pos[1].lo = s->pos[2].lo = 0x3200;
    s->nose[2] = 0xFFFF;
    s->roof[1] = 0x7FFF;
    s->side[0] = 0xFFFF;
    s->shape = orig_word(0x6181 + 4 * (uint16_t)type);
    s->energy = h->energy;
    s->role = h->role & 0x6F;
    s->flags = (h->arms & SHIP_MISSILES) | (h->role & SHIP_POD) | SHIP_THINKS;
    s->speed = h->top >> 1;
    s->mind = 0x7E;
    if (!(s->role & ROLE_HOSTILE)) {
        HI(s->pos[0].lo) = rnd() & 7;
        HI(s->pos[1].lo) = rnd() & 7;
    }
    LO(s->pos[0].lo) = rnd();
    LO(s->pos[1].lo) = rnd();
    r = rnd();
    s->pos[0].hi = (uint8_t)(r << 7);
    s->pos[1].hi = (uint8_t)(r << 6) & 0x80;
}

/* A ship at the place of another one. */
static uint8_t make_at(ship_t *from, uint8_t type)
{
    uint8_t n = slot_find();

    if (!n)
        return 0;
    ship_make(n, type);
    memcpy(made, from, 0x1B);
    return 1;
}

/* A ship close to us, that looks away. */
static void make_here(uint8_t slot, uint8_t type)
{
    ship_make(slot, type);
    HI(made->nose[2]) &= 0x7F;
    HI(made->side[0]) &= 0x7F;
    made->pos[0].lo = 0;
    HI(made->pos[1].lo) = 0;
    made->pos[2].lo = 0;
}

static void slant(void)
{
    HI(made->nose[0]) = rnd() & 0x87;
    HI(made->nose[1]) = rnd() & 0x87;
}

/* Turns a new ship by a right angle about one axis or another, in turn. */
static void look_away(ship_t *s)
{
    uint16_t *v = s->nose;
    uint8_t i, was;

    other_ways ^= 1;
    for (i = 3; i; --i, ++v) {
        was = HI(v[0]);
        if (other_ways) {
            HI(v[0]) = HI(v[3]);
            HI(v[6]) ^= 0x80;
        } else
            HI(v[0]) = HI(v[3]) ^ 0x80;
        HI(v[3]) = was;
    }
}

uint8_t launch_missile(ship_t *from)
{
    if (!make_at(from, TYPE_MISSILE))
        return 0;
    made->speed += my_speed;
    made->mind = 0;
    made->kind |= KIND_MISSILE;
    return 1;
}

uint8_t launch_ours(uint8_t target)
{
    uint8_t n = SLOT_OWN;

    if (ships[SLOT_OWN].energy) {
        n = slot_find();
        if (!n)
            return 0;
    }
    make_here(n, TYPE_MISSILE);
    made->pos[2].lo = 0x006A;
    made->pos[1].lo = 0x29;
    made->pos[1].hi = 0x80;
    made->mind = target;
    made->kind |= KIND_MISSILE;
    return 1;
}

/* What: 1 a Viper, 2 a trader, 3 a Thargon, 4 a Thargoid, 5 a Sidewinder
 * or a Krait, as in header byte 10. The station turns what it launches. */
uint8_t launch_ship(ship_t *from, uint8_t what)
{
    uint8_t type = TYPE_VIPER, r;

    if (what != 1) {
        r = rnd() & 1;          /* taken for all of them */
        if (what == 2)
            type = TYPE_TRADER + r;
        else if (what == 3)
            type = TYPE_THARGON;
        else if (what == 4)
            type = TYPE_THARGOID;
        else if (what == 5)
            type = TYPE_PACK + (rnd() & 1);
        else
            return 0;
    }
    if (!make_at(from, type))
        return 0;
    if (!(from->kind & KIND_STATION))
        look_away(made);
    if (from->role & ROLE_HOSTILE)
        made->role |= ROLE_HOSTILE;
    return 1;
}

static uint8_t leave_thing(ship_t *from, uint8_t type)
{
    if (!make_at(from, type))
        return 0;
    made->flags &= ~SHIP_THINKS;
    made->kind = KIND_SCOOP | KIND_NO_STOP;
    made->roll = 0x80;
    return 1;
}

uint8_t launch_canister(ship_t *from)
{
    return leave_thing(from, TYPE_CANISTER);
}

uint8_t launch_pod(ship_t *from)
{
    return leave_thing(from, TYPE_POD);
}

/* Two pieces of a ship that burst. */
uint8_t break_up(ship_t *from, uint8_t type)
{
    uint8_t i;

    for (i = 2; i; --i) {
        if (!make_at(from, type))
            return 0;
        look_away(made);
        made->kind = KIND_SCOOP | KIND_NO_STOP;
        made->flags &= ~SHIP_THINKS;
        made->roll |= 0x80;
    }
    return 1;
}

/* A piece of our own ship. */
uint8_t debris(uint8_t type)
{
    uint8_t n = slot_find();

    if (!n)
        return 0;
    make_here(n, type);
    slant();
    made->flags &= ~SHIP_THINKS;
    made->pos[0].lo = (rnd() & 0x3F) | 0x10;
    made->pos[0].hi = (HI(made->nose[0]) & 0x80) ^ 0x80;
    made->pos[1].lo = (rnd() & 0x3F) | 0x10;
    made->pos[1].hi = (HI(made->nose[1]) & 0x80) ^ 0x80;
    made->pos[2].lo = 0x19;
    made->roll = rnd();
    made->speed = (rnd() & 0x1F) | 8;
    return 1;
}

/* We leave in the pod and see our ship go. It takes slot 6. */
void our_pod(void)
{
    make_here(6, TYPE_TRADER);
    slant();
    made->pos[1].hi = 0x80;
    made->pos[1].lo = 0x1C;
    made->flags &= ~SHIP_THINKS;
    made->pos[2].lo = 0x4C;
    made->pitch = 0xC0;
    made->speed += my_speed;
}

void thargoids(void)
{
    uint8_t n = 3 + (rnd() & 1), slot, r;

    for (; n; --n) {
        slot = slot_find();
        if (!slot)
            return;
        ship_make(slot, TYPE_THARGOID);
        made->mind |= 1;
        r = (rnd() & 0x0F) | 4;
        HI(made->pos[2].lo) = r;
        HI(made->pos[0].lo) = (r >> 3) & 1;
        HI(made->pos[1].lo) = 0;
        slant();
    }
}

/* One ship. Some have an E.C.M., and a Thargoid always. */
static uint8_t one(uint8_t type)
{
    uint8_t n = slot_find();

    if (!n)
        return 0;
    ship_make(n, type);
    if (type == TYPE_THARGOID || rnd() < 0x33)
        made->mind |= 1;
    return 1;
}

static void pack(void)
{
    uint8_t r = rnd() & 3, n, slot;

    for (n = 2 + (r >> 1) + (r & 1); n; --n) {
        slot = slot_find();
        if (!slot)
            return;
        r = rnd() & 1;
        ship_make(slot, TYPE_PACK + r);
    }
}

/* The ship of the mission. With no room for it, the original jumps into the
 * ROM; here it does not come. */
static void mission_ship(void)
{
    uint8_t n = slot_find();

    if (!n)
        return;
    cloaked = 1;
    ship_make(n, TYPE_MISSION);
    made->mind |= 1;
    made->kind |= KIND_MISSION;
    made->flags |= 4;
    pack();
}

void visitors(void)
{
    uint8_t crime, r, luck, rule, n;

    if (!cloaked && rnd() != 0xFF && (cmdr.missions & 0x42) == 2) {
        mission_ship();
        return;
    }
    crime = (uint8_t)((cmdr.hold[3] + cmdr.hold[6]) << 1) + cmdr.hold[10];
    r = rnd();
    luck = r - crime;
    if (r >= crime) {
        if (luck >= 0x5A)
            return;
        if (luck >= 0x50) {
            n = slot_find();
            if (!n)
                return;
            ship_make(n, TYPE_ASTEROID);
            HI(made->nose[2]) |= 0x80;
            made->flags &= ~SHIP_THINKS;
            made->roll = 0xC0;
            return;
        }
    }
    if (cmdr.mission == 4) {
        one(TYPE_THARGOID);
        return;
    }
    if (cmdr.mission == 1) {
        one(TYPE_TRADER + 1);
        return;
    }
    n = luck & 7;
    rule = cmdr.government & 7;
    if (rule) {
        ++n;
        if (rule >= n)
            return;
    }
    if (luck & 8) {
        /* A lone hunter */
        if (!slot_find())
            return;
        r = rnd() & 0x3F;
        if (!r)
            n = TYPE_THARGOID;
        else if (r < 0x0C)
            n = TYPE_FER;
        else if (r < 0x1E)
            n = 13;
        else
            n = r < 0x2E ? 12 : 11;
        one(n);
        return;
    }
    r = rnd();
    if ((r & 7) >= n) {
        pack();
        return;
    }
    r = (uint8_t)(r << 3) | (r >> 5);
    n = r & 7;
    if (n < 2)
        one(TYPE_ROCK + (r >> 7));
    else
        one(TYPE_TRADER + ((n - 1) >> 2));
}
