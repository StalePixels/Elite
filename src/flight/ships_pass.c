/* All ships, once a pass: they think, move, hit us and burst. */
#include "flight/inner.h"

uint8_t tag;
uint8_t drain;
uint8_t hurt_front, hurt_rear;
uint8_t others, any_ship, blocked;
uint8_t thinkers;
uint8_t angry;
uint8_t bombing;
uint8_t at_dock;

/* The original has no clock: the drawing of a ship makes the pass longer, by its
 * lines and its size on the screen. These are its times, in 1/36 of 1/50 s. */
uint16_t work;
#define WORK_SHIP 17
#define WORK_DRAWN 23
#define WORK_LINES(n) ((uint16_t)(n) * 11 >> 2)
#define WORK_BURST 160

/* The highest speed of the last ship that was looked at. The energy bomb of
 * the original tests this, and not the ship that it is about to destroy, to
 * spare the Thargoids. */
uint8_t last_top;

/* A ship goes away: missiles after a missile burst, and our own missile
 * loses its target. */
void ship_gone(ship_t *s)
{
    ship_t *o = ships + 1;
    uint8_t n;

    if (s->kind & KIND_MISSILE)
        for (n = SLOTS - 1; n; --n, ++o)
            if (o->energy && o->mind == tag)
                o->flags |= SHIP_HIT;
    if (missile_state == 2 && missile_target == tag) {
        missile_state = 0;
        say(SAY_UNLOCKED);
    }
}

void ships_clear(void)
{
    uint8_t n;

    ships[SLOT_STATION].role &= ~ROLE_HOSTILE;
    angry = 0;
    for (n = 1; n < SLOTS; ++n)
        ships[n].energy = 0;
}

static void hurt(ship_t *s, uint8_t n)
{
    if (s->pos[2].hi & 0x80)
        hurt_rear += n;
    else
        hurt_front += n;
}

/* What is scooped: 0 to 16 a good, 0xFF the device of the mission. */
static void scooped(uint8_t good)
{
    uint8_t crime = 0;

    say(SAY_SCOOPED);
    if (good == 0xFF) {
        cmdr.missions |= 0x40;
        ++cmdr.kills[2];
        messages[SAY_SCOOPED][1] = 0x7D;
        return;
    }
    --cmdr.space;
    ++cmdr.hold[good];
    messages[SAY_SCOOPED][1] = 0xD0 + good;
    if (good == 10)
        crime = 2;
    else if (good == 3 || good == 6)
        crime = 4;
    cmdr.legal += crime;
    if (cmdr.legal < crime)
        cmdr.legal = 0xFF;
}

/* Into the station. 0 when that ends the game. */
static uint8_t dock_test(ship_t *s)
{
    uint8_t x, y;

    if (!(HI(s->nose[2]) & 0x80) || (s->pos[2].hi & 0x80) || (s->role & ROLE_HOSTILE))
        return 0;
    x = HI(s->nose[0]) << 1;
    y = HI(s->nose[1]) << 1;
    if (x >= 0xDC || y >= 0xDC)
        return 0;
    if (x < 0x3C && y < 0x3C)
        at_dock = 1;
    else {
        sounds |= SOUND_HURT;
        hurt_front += 12 + (uint8_t)(my_speed << 1);
    }
    return 1;
}

static void collide(ship_t *s, head_t *h)
{
    uint16_t box = h->size;
    uint8_t n;

    if (dead)
        return;
    if (s->kind & KIND_SCOOP)
        box = 0xB4;
    else if ((s->kind & KIND_MISSILE) && !s->mind)
        box += 0x100;
    if (s->pos[0].lo >= box || s->pos[1].lo >= box || s->pos[2].lo >= box
        || (s->pos[2].hi & 0x7F))
        return;

    if (s->kind & KIND_SCOOP) {
        if ((s->pos[1].hi & 0x80) && cmdr.scoops) {
            s->energy = 0;
            ship_gone(s);
            if (cmdr.space) {
                n = h->drops >> 4;
                if (n)
                    ++n;
                else if (cloaked == 3) {
                    cloaked = 0;
                    n = 0xFF;
                } else
                    n = rnd() & 7;
                scooped(n);
                return;
            }
        }
    } else if (s->kind & KIND_STATION) {
        if (!dock_test(s))
            dead = 1;
        return;
    }
    n = s->energy;
    s->energy = 0;
    if (!(s->kind & KIND_MISSILE))
        n = 0;
    if (s->kind & KIND_MISSION)
        cloaked = 0;
    sounds |= SOUND_BURST;
    hurt(s, n + 0x50);
    ship_gone(s);
}

uint8_t in_front(const coord_t *pos)
{
    return !(((pos[view & 2 ? 0 : 2].hi >> 7) ^ (view >> 1) ^ view) & 1);
}

/* What the view finds in the original, and the rules need: the ship in our
 * sights, a ship that has turned to us, and the side of a near ship. */
static void sights(ship_t *s, head_t *h)
{
    coord_t *deep;
    uint16_t depth;
    uint8_t x, y, size, sum;

    if (view > VIEW_RIGHT)
        return;
    deep = view & 2 ? s->pos : s->pos + 2;
    if (!in_front(s->pos))
        return;
    depth = deep->lo;
    if (depth <= h->size)
        return;
    x = project(view & 2 ? s->pos[2].lo : s->pos[0].lo, depth);
    y = project(s->pos[1].lo, depth);
    size = project(h->size, depth);
    if (!((y >= size && (uint8_t)(y - size) >= 0x40)
          || (x >= size && (uint8_t)(x - size) >= 0x80))) {
        sum = x + y;
        if (sum >= x) {
            if (sum < size && HI(s->pos[2].lo) < 0x2C)
                in_sights = tag;
            if ((s->flags & SHIP_THINKS) && (s->role & ROLE_HOSTILE) && sum < 0x20
                && ((view & 2 ? HI(s->nose[0]) : HI(s->nose[2])) & 0x7F) >= 0x40)
                s->kind &= ~KIND_TURNS;
        }
        if (s->flags & SHIP_HIT) {
            work += WORK_BURST;
            return;
        }
        if (!(cloaked == 1 && (s->kind & KIND_MISSION)) && HI(depth) < h->dot) {
            side_make(s);
            work += WORK_DRAWN + WORK_LINES(h->counts[1]) + size;
        }
    }
    /* The original takes a random number for the end of its laser. */
    if (s->flags & SHIP_FIRES)
        rnd();
}

/* The pass after a ship burst. */
static void ship_ends(ship_t *s, head_t *h)
{
    uint16_t n;

    s->flags &= ~SHIP_BURNS;
    s->pitch = 0;
    s->roll = 0xC0;
    if (!(s->kind & KIND_MISSILE)) {
        sounds |= SOUND_BURST;
        if (cloaked != 3 && (s->kind & KIND_MISSION))
            cloaked = 0;
    }
    s->energy = 0;
    ship_gone(s);
    n = h->bounty[0] | ((uint16_t)h->bounty[1] << 8);
    if (n) {
        message_number = n;
        say(SAY_BOUNTY);
        cmdr.cash_low += n;
        if (cmdr.cash_low >= 10000) {
            cmdr.cash_low -= 10000;
            ++cmdr.cash_high;
        }
    }
    kill_add((h->worth[0] | ((uint16_t)h->worth[1] << 8)) >> 1);
    if (s->role & ROLE_CRIME)
        cmdr.legal |= 0x40;
}

static void ship_pass(ship_t *s, head_t *h)
{
    any_ship = 1;
    work += WORK_SHIP;
    if (!(s->kind & KIND_STATION)) {
        others = 1;
        if (bombing && last_top != 0x27)
            s->flags |= SHIP_HIT;
    }
    if (!(s->kind & KIND_NO_STOP))
        blocked = 1;
    if ((s->role & ROLE_HOSTILE) && (s->role & ROLE_CRIME))
        angry = 1;
    if (angry || ships[SLOT_OWN].energy)
        s->role |= ROLE_HOSTILE;
    last_top = h->top;
    s->flags &= ~SHIP_FIRES;

    if ((s->flags & (SHIP_HIT | SHIP_BURNS)) == SHIP_BURNS) {
        ship_ends(s, h);
        return;
    }
    if (!(s->flags & (SHIP_HIT | SHIP_BURNS))) {
        if (s->flags & SHIP_THINKS) {
            if (s->kind & KIND_MISSILE)
                missile_think(s, h);
            else if (!((tag ^ pass_count) & 3))
                ship_think(s, h);
            last_top = h->top;
        }
        ship_move(s);
        ship_true(s);
    }
    collide(s, h);
    sights(s, h);
    if (s->flags & SHIP_HIT)
        s->flags = (s->flags & ~SHIP_HIT) | SHIP_BURNS;
}

void ships_pass(void)
{
    ship_t *s;
    uint8_t n;

    if (cmdr.mission == 4)
        ships[SLOT_STATION].role |= ROLE_HOSTILE;
    --pass_count;
    if (!pass_count && !near_planet && !witch && thinkers < 4)
        visitors();
    drain = hurt_front = hurt_rear = 0;
    in_sights = others = any_ship = blocked = 0;
    thinkers = 0;
    for (s = ships + 1, n = 6; n; --n, ++s)
        if (s->energy && (s->flags & SHIP_THINKS))
            ++thinkers;
    for (tag = SLOTS, s = ships, n = 0; tag; --tag, ++s, ++n)
        if (s->energy)
            ship_pass(s, head_of[n]);
    tag = 1;
    bombing = 0;
    if (!blocked)
        angry = 0;
}
