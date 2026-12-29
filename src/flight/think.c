/* What a ship decides. All chances are the original's (0xF733). */
#include "flight/inner.h"

/* Towards or away from the way, by the products of its directions with it. */
static void steer(ship_t *s, head_t *h)
{
    uint8_t away = (uint8_t)(unit(way) >> 8), nose, roof, side, n;

    nose = dot_of(s->nose, way);
    roof = dot_of(s->roof, way);
    side = dot_of(s->side, way);

    /* First it rolls until the way is above or below it, then it pitches. */
    n = side & 0x7F;
    if (n) {
        n = (uint8_t)(n + (n >> 3) + ((n >> 2) & 1)) >> 2;
        if (n > 0x0F)
            n = 0x0F;
        s->roll = (((side ^ roof) & 0x80) >> 1) | n;
    }
    if (n < 4) {
        n = nose & 0x80 ? (uint8_t)(0x3F - ((uint8_t)(nose << 1) >> 2)) >> 1 : 0x3F;
        s->pitch = ((roof & 0x80) >> 1) | (n >> 2);
    }

    s->accel = 0;
    if (s->mind & 0x80) {
        s->accel = 2;
        return;
    }
    if (!(nose & 0x80)) {
        if (away >= (s->kind & KIND_MISSILE ? 3 : 0x0B))
            s->accel = away < 0x12 ? -1 : -2;
        return;
    }
    if (away >= (s->kind & KIND_MISSILE ? 2 : 0x0A))
        s->accel = away < 0x10 ? 2 : 1;

    /* The laser */
    if (!(s->role & ROLE_HOSTILE)
        || !((s->pos[2].hi ^ (uint8_t)(s->nose[2] >> 8)) & 0x80))
        return;
    n = h->aim;
    if (!cmdr.kills[2])
        n >>= 1;
    if (rnd() >= n || (s->kind & 0x0F) || away >= 0x0C || !(nose & 0x40))
        return;
    s->flags |= SHIP_FIRES;
    if (away >= 4 && !(nose & 0x20))
        return;
    sounds |= SOUND_HURT;
    if (s->pos[2].hi & 0x80)
        hurt_rear += 7;
    else
        hurt_front += 7;
}

/* A quarter of the place of the ship, as a direction. */
static void way_make(ship_t *s, uint8_t turn)
{
    uint8_t i;

    for (i = 0; i < 3; ++i)
        way[i] = (s->pos[i].lo >> 2)
            | ((uint16_t)((s->pos[i].hi ^ turn) & 0x80) << 8);
}

static void come(ship_t *s, head_t *h)
{
    way_make(s, 0x80);
    s->kind &= ~KIND_TURNS;
    steer(s, h);
}

static void leave(ship_t *s, head_t *h)
{
    way_make(s, 0);
    s->kind |= KIND_TURNS;
    steer(s, h);
}

static uint8_t within(ship_t *s, uint8_t side, uint8_t depth)
{
    return (uint8_t)(s->pos[0].lo >> 8) < side && (uint8_t)(s->pos[1].lo >> 8) < side
        && (uint8_t)(s->pos[2].lo >> 8) < depth;
}

/* A missile needs a ship with this role to steer the Thargons. */
static uint8_t has_mother(void)
{
    ship_t *s = ships + 1;
    uint8_t n;

    for (n = 6; n; --n, ++s)
        if (s->energy && s->role == 0x0C)
            return 1;
    /* A fault of the original: a ship with role 0x0B in slot 6 counts. */
    return ships[6].energy && ships[6].role == 0x0B;
}

static void station_think(ship_t *s)
{
    uint8_t r;

    if (thinkers >= 4)
        return;
    r = rnd();
    if (!(s->role & ROLE_HOSTILE)) {
        if (r < 2)
            launch_ship(s, 2);
        return;
    }
    if (r >= 0x24)
        return;
    if (cmdr.mission != 4)
        launch_ship(s, 1);
    else if (rnd() < 0x88)
        launch_ship(s, 4);
}

/* Weak ships use what they have. 0: the ship has nobody aboard any more. */
static uint8_t in_need(ship_t *s, head_t *h)
{
    uint8_t half = s->energy, what;

    if (half >= 0x80 || (half <<= 1) >= h->energy)
        return 1;
    if (half < 0x40 && (uint8_t)(half << 2) < h->energy) {
        if (rnd() < s->mind)
            return 2;
        if (s->flags & SHIP_POD) {
            if (!launch_pod(s))
                return 1;
            s->flags &= ~(SHIP_POD | SHIP_THINKS);
            return 0;
        }
        if (h->drops)
            launch_canister(s);
        return 1;
    }
    if (!(s->flags & SHIP_MISSILES) || rnd() >= 0x80 || ecm_time)
        return 1;
    what = h->arms & 0xF0;
    if (!what) {
        if (launch_missile(s)) {
            --s->flags;
            say(SAY_MISSILE);
        }
    } else if (launch_ship(s, what >> 4))
        --s->flags;
    return 1;
}

void ship_think(ship_t *s, head_t *h)
{
    uint8_t energy, need;

    energy = s->energy + (h->energy >= 0xF0 ? 4 : 1);
    if (h->energy < energy)
        energy = h->energy;
    if (cloak)
        return;
    if (cloaked) {
        if (energy >= 0x50 && cloaked == 2)
            cloaked = 1;
        else if (cloaked == 1) {
            if (energy < 0x34)
                cloaked = 2;
            else
                energy -= 2;
        }
    }
    s->energy = energy;

    need = in_need(s, h);
    if (!need)
        return;
    if (need == 1 && h->role == 0x04) {
        if (!has_mother()) {
            s->flags &= ~SHIP_THINKS;
            s->kind |= KIND_SCOOP;
            s->speed >>= 1;
            return;
        }
    } else {
        if ((s->mind & 1) && !(cmdr.mission == 4 && (cmdr.missions & 0x80))
            && !ecm_time && ships[SLOT_OWN].energy) {
            /* The original takes a random number here and does not use it. */
            if (!(s->kind & KIND_STATION))
                rnd();
            ecm_time = 10;
        }
        if (s->kind & KIND_STATION) {
            station_think(s);
            return;
        }
    }

    if ((s->role & ROLE_HUNTER) && cmdr.legal >= 40)
        s->role |= ROLE_HOSTILE;
    if (within(s, 2, 4) || ((s->kind & KIND_TURNS) && within(s, 10, 12))) {
        leave(s, h);
        return;
    }
    if (!(s->role & ROLE_HOSTILE))
        return;
    if (cmdr.mission != 4 && ships[SLOT_STATION].energy) {
        if (s->role & ROLE_DOCKS)
            leave(s, h);
        else
            come(s, h);
        return;
    }
    if ((s->mind & 0x7F) >= 8)
        come(s, h);
    else {
        s->mind |= 0x80;
        leave(s, h);
    }
}

void missile_think(ship_t *s, head_t *h)
{
    ship_t *t;
    uint8_t i;

    if (ecm_time) {
        s->flags = (s->flags & ~SHIP_THINKS) | SHIP_HIT;
        return;
    }
    if (!s->mind) {
        come(s, h);
        return;
    }
    t = ships + (uint8_t)(8 - s->mind);
    for (i = 0; i < 3; ++i)
        way[i] = sm_less((t->pos[i].lo >> 1) | ((uint16_t)(t->pos[i].hi & 0x80) << 8),
                         (s->pos[i].lo >> 1) | ((uint16_t)(s->pos[i].hi & 0x80) << 8));
    for (i = 0; i < 3; ++i)
        if ((way[i] & 0x7FFF) >= 0x20) {
            steer(s, h);
            return;
        }
    s->flags |= SHIP_HIT;
    if (t->kind & KIND_STATION) {
        if (cmdr.mission != 4)
            return;
        cmdr.mission |= 8;
        cmdr.stock[16] = 0;     /* a fault of the original */
        kill_add(0xFFFF);
        t->kind |= KIND_LOST;
    }
    t->flags |= SHIP_HIT;
}
