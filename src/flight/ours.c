/* Our own ship: laser, E.C.M., missiles, bomb and pod, energy and damage,
 * and what the instruments measure. */
#include "flight/inner.h"

#define FULL 0xA0

#define KEY_FIRE 0x01           /* keys[3] */
#define KEY_ARM 0x02
#define KEY_LAUNCH 0x04
#define KEY_DISARM 0x08
#define KEY_ECM 0x10
#define KEY_BOMB 0x20
#define KEY_POD 0x40

uint8_t pod_time;               /* passes until the pod is home */
static uint8_t strain;          /* damage that came through the shields */
static uint8_t fired;           /* the laser fired in the pass before */

void ours_reset(void)
{
    uint8_t i;

    missile_state = laser_heat = cabin_heat = docker_on = 0;
    shield_front = shield_rear = altitude = FULL;
    for (i = 0; i < 4; ++i)
        bank[i] = FULL;
}

void kill_add(uint16_t n)
{
    uint16_t low = cmdr.kills[0] | ((uint16_t)cmdr.kills[1] << 8);

    low += n;
    cmdr.kills[0] = (uint8_t)low;
    cmdr.kills[1] = (uint8_t)(low >> 8);
    if (low < n) {
        ++cmdr.kills[2];
        say(SAY_KILLS);
    }
}

/* What a shot does to the ship in the sights. */
static void shot(uint8_t power)
{
    ship_t *s = ships + (uint8_t)(8 - in_sights);
    head_t *h = head_of[8 - in_sights];
    uint8_t mind;

    s->role |= ROLE_HOSTILE;
    sounds |= SOUND_HIT;
    if ((s->kind & KIND_STATION) || (s->flags & SHIP_BURNS))
        return;
    mind = s->mind - 0x0E;
    if (s->mind < 0x0E)
        mind = 6 + (mind & 1);
    s->mind = (s->mind & 0x80) | (mind & 0x7F);
    if (s->energy == 0xFF)
        return;
    mind = s->energy;
    s->energy -= power;
    if (mind > power)
        return;

    s->flags |= SHIP_HIT;
    s->energy = 0xFF;
    if ((s->kind & KIND_MISSION) && cloaked && cloaked != 3) {
        cloaked = 3;
        launch_canister(s);
    } else if (h->drops & 0x0F)
        launch_canister(s);
    else if (h->energy >= 0x55)
        break_up(s, TYPE_PLATE);
    else if (h->energy == 0x3C && power == 50)
        break_up(s, TYPE_SPLINTER);
}

static void laser(void)
{
    uint8_t was = fired, kind, wait = 0, power;

    fired = 0;
    laser_heat = laser_heat < 2 ? 0 : laser_heat - 2;
    if (!(keys[3] & KEY_FIRE))
        return;
    keys[3] &= ~KEY_FIRE;
    if (laser_heat >= 0x90)
        return;
    kind = cmdr.laser[view];
    if (!kind)
        return;
    if (kind == 1)
        wait = 1;
    else if (kind == 4)
        wait = 7;
    fired = 1;
    if (was && (pass_count & wait))
        return;

    firing = 1;
    ++drain;
    sounds |= SOUND_LASER;
    power = kind < 3 ? 15 : kind == 3 ? 23 : 50;
    laser_heat += wait ? 8 : 10;
    if (laser_heat > FULL)
        laser_heat = FULL;
    if (in_sights)
        shot(power);
    rnd();                      /* where the original draws the end of it */
}

void guns_and_ecm(void)
{
    uint8_t key;

    firing = 0;
    if (dead) {
        my_pitch = my_speed = 0;
        return;
    }
    if (view > VIEW_RIGHT)
        return;
    if (cmdr.laser[view])
        laser();
    if ((cmdr.missions & 0x80) && cmdr.mission == 4)
        return;
    key = keys[3] & KEY_ECM;
    keys[3] &= ~KEY_ECM;
    if (!ecm_time) {
        if (cmdr.ecm && key) {
            cmdr.ecm |= 0x80;
            ecm_time = 10;
        }
        return;
    }
    sounds |= SOUND_ECM;
    if (!--ecm_time)
        cmdr.ecm &= 0x7F;
    if (cmdr.ecm)
        ++drain;
}

void missile_keys(void)
{
    uint8_t k = keys[3];

    if (!cmdr.missiles)
        return;
    if (missile_state == 1 && !missile_target && in_sights) {
        missile_target = in_sights;
        missile_state = 2;
        asks |= ASK_BEEP;
    }
    if (k & KEY_ARM) {
        if (missile_state != 2) {
            missile_state = 1;
            missile_target = 0;
        }
    } else if (k & KEY_LAUNCH) {
        if (missile_state != 2)
            return;
        if (!launch_ours(missile_target)) {
            say(SAY_NO_ROOM);
            return;
        }
        missile_state = 0;
        sounds |= SOUND_MISSILE;
        --cmdr.missiles;
    } else if (k & KEY_DISARM)
        missile_state = 0;
}

void bomb_key(void)
{
    if (!(keys[3] & KEY_BOMB) || !cmdr.bomb)
        return;
    cmdr.bomb = 0;
    bombing = 1;
    sounds |= SOUND_BOMB;
    flash = 0x28;
}

uint8_t pod_key(void)
{
    uint8_t i;

    if (pod_time)
        return !--pod_time;
    if (!(keys[3] & KEY_POD) || !cmdr.pod || witch)
        return 0;
    pod_time = 0x18;
    rate_speed = 0x0010;
    cmdr.legal = 0;
    cmdr.pod = 0;
    /* A fault of the original: it begins one byte too early, and the last
     * good stays. */
    cmdr.market = 0;
    for (i = 0; i < 16; ++i)
        cmdr.hold[i] = 0;
    cmdr.missions &= ~0x20;
    cmdr.space = cmdr.bay ? 35 : 20;
    our_pod();
    chosen.x = cmdr.here[3];
    chosen.y = cmdr.here[1];
    return 0;
}

/* Takes n from the banks, `times` times, from the first bank on. */
static void banks_take(uint8_t n, uint8_t times)
{
    uint8_t i = 0;

    while (times) {
        if (bank[i] >= n) {
            bank[i] -= n;
            --times;
            continue;
        }
        bank[i] = 0;
        if (++i == 4) {
            dead = 1;
            return;
        }
    }
}

/* Damage breaks a thing or destroys a tonne of cargo. */
static void lose_thing(void)
{
    uint8_t n = dust >> 2, *thing;

    if (message_text == 0xFD)
        return;
    if (!n) {
        fuel_lose();
        return;
    }
    if (n > 16)
        return;
    if (--n < 6) {
        if (n)
            n += 2;
        thing = &cmdr.ecm + n;
        if (!*thing)
            return;
        *thing = 0;
        message_name = 0x6C + n;
    } else {
        thing = cmdr.hold + (uint8_t)(n - 4);
        if (!*thing)
            return;
        --*thing;
        ++cmdr.space;
        message_name = 0xCC + n;
    }
    say(SAY_LOST);
}

static void shield_take(uint8_t *shield, uint8_t n)
{
    uint8_t times;

    if (!n) {
        if (strain)
            --strain;
        return;
    }
    if (n >= 0x46)
        lose_thing();
    for (times = 5; times; --times) {
        if (*shield < n) {
            *shield = 0;
            if (!--times)
                return;
            banks_take(n, times);
            strain += 5;
            if (strain >= 13)
                lose_thing();
            return;
        }
        *shield -= n;
    }
}

static void recharge(void)
{
    uint8_t i;

    for (i = 4; i; )
        if (bank[--i] != FULL) {
            ++bank[i];
            return;
        }
    if (shield_front != FULL)
        ++shield_front;
    if (shield_rear != FULL)
        ++shield_rear;
}

void damage_and_recharge(void)
{
    if (!danger)
        return;
    if (bank[3] != FULL)
        danger = DANGER_FLASH;
    if (cmdr.unit)
        recharge();
    recharge();
    shield_take(&shield_front, hurt_front);
    shield_take(&shield_rear, hurt_rear);
    banks_take(cloak ? drain + 1 : drain, 4);
}

/* --- Distances ------------------------------------------------------------- */

/* The length of x, y, z, which come as sizes. They are made as large as a
 * word can be, and their high bytes are used. */
static uint16_t length(uint16_t x, uint16_t y, uint16_t z)
{
    uint8_t scale = 1, over = 0;
    uint16_t sum, add;

    if (!(x | y | z))
        return 0;               /* the original never ends here */
    while (!((x | y | z) & 0x8000)) {
        x <<= 1;
        y <<= 1;
        z <<= 1;
        scale <<= 1;
    }
    sum = MUL(HI(z), HI(z));
    add = MUL(HI(y), HI(y));
    sum += add;
    if (sum < add)
        ++over;
    add = MUL(HI(x), HI(x));
    sum += add;
    if (sum < add)
        ++over;
    if (over) {
        sum = (sum >> 2) | ((uint16_t)over << 14);
        scale >>= 1;
        if (!scale) {
            sum = root(sum);
            return sum & 0x8000 ? 0 : sum << 1;
        }
    }
    sum = root(sum);
    while (scale >>= 1)
        sum >>= 1;
    return sum;
}

#define NEAR(p, n) (((p)[0].hi & 0x7F) < (n) && ((p)[1].hi & 0x7F) < (n) \
                    && ((p)[2].hi & 0x7F) < (n))
#define SMALL_LENGTH(p) length((p)[0].lo, (p)[1].lo, (p)[2].lo)

/* Heat or the lack of height, for a depth below 0x10000. It is dangerous. */
static uint8_t closeness(uint16_t deep)
{
    uint8_t v = (uint8_t)(((deep << 1) + (deep >> 1)) >> 8);

    if (v >= 0x78)
        danger = DANGER_FLASH;
    else if (v >= 0x50) {
        if (danger != DANGER_FLASH)
            danger = DANGER_RED;
    } else if (danger == DANGER_GREEN)
        danger = DANGER_YELLOW;
    return v;
}

static uint16_t words(coord_t *p)
{
    return ((uint16_t)(p->hi & 0x7F) << 8) | (uint8_t)(p->lo >> 8);
}

static uint8_t bearing(uint16_t n, uint8_t low, uint16_t d, uint8_t sign)
{
    return (uint8_t)(div16(n, low, d) >> 13) | (sign & 0x80);
}

void distances(void)
{
    uint16_t d;
    coord_t *p;

    near_sun = 0;
    if (NEAR(sun, 1)) {
        d = SMALL_LENGTH(sun);
        if (d) {
            near_sun = 1;
            d = -d;
            if (d > 0x4000) {
                dead = 1;
                return;
            }
            scooping = d > 0x2000;
            cabin_heat = closeness(d);
        }
    }
    if (NEAR(planet, 1)) {
        d = SMALL_LENGTH(planet);
        if (d) {
            d = -d;
            if (d > 0x4000) {
                dead = 1;
                return;
            }
            altitude = FULL - closeness(d);
        }
    }
    near_planet = NEAR(planet, 2);
    if (near_planet && near_station) {
        p = ships[SLOT_STATION].pos;
        d = SMALL_LENGTH(p);
        if (!d)
            d = 0xFFFF;
        compass[0] = bearing(p[0].lo, 0, d, p[0].hi);
        compass[1] = bearing(p[1].lo, 0, d, p[1].hi);
    } else {
        /* The planet, or near it the station that is out of reach. */
        p = near_planet ? ships[SLOT_STATION].pos : planet;
        d = length(words(p), words(p + 1), words(p + 2));
        if (!d)
            d = 0xFFFF;
        compass[0] = bearing(words(p), (uint8_t)p[0].lo, d, p[0].hi);
        compass[1] = bearing(words(p + 1), (uint8_t)p[1].lo, d, p[1].hi);
    }
    compass[2] = p[2].hi >> 7;
}

/* --- The nova ------------------------------------------------------------- */

/* The radius of the last ring of the launch: the first size of a nova that
 * begins behind us. */
#define RING_LEFT 128

/* Whether v is 2 or more times the depth: then the sun is out of the view. */
static uint8_t is_wide(coord_t *p, coord_t *deep)
{
    uint16_t v = words(p), d = words(deep);
    uint8_t v_low = (uint8_t)p->lo, d_low = (uint8_t)deep->lo;

    if (v < d || (v == d && v_low <= d_low))
        return 0;
    if (v < 0x100) {
        v = p->lo;
        d = deep->lo;
        while (v && !(v & 0x8000)) {
            v <<= 1;
            d <<= 1;
        }
    } else
        while (!(v & 0x8000)) {
            v = (v << 1) | (v_low >> 7);
            d = (d << 1) | (d_low >> 7);
            v_low <<= 1;
            d_low <<= 1;
        }
    if (d & 0x8000)
        return 0;
    return v >= (uint16_t)((d << 1) | (d_low >> 7));
}

static uint8_t sun_radius(void)
{
    coord_t *p = view & 2 ? sun : sun + 2;
    uint16_t d;

    if (view > VIEW_RIGHT || (((p->hi >> 7) ^ (view >> 1) ^ view) & 1)
        || is_wide(view & 2 ? sun + 2 : sun, p) || is_wide(sun + 1, p))
        return 0;
    d = words(p);
    if (d < 0x100) {
        if (p->lo <= 0xA000)
            return 255;
        return div8(0xA000, (uint8_t)d);
    }
    if (d > 0xA000)
        return 0;
    /* 160 * 65536 / (256 * d), with 8 bits of d */
    {
        uint16_t n = 0x00A0;

        while (!(d & 0x8000)) {
            d <<= 1;
            n <<= 1;
        }
        return div8(n, (uint8_t)(d >> 8));
    }
}

void nova_grow(void)
{
    if (!nova_on)
        return;
    if (!nova_radius)
        nova_radius = RING_LEFT;
    ++cabin_heat;
    nova_radius += 2;
    if (nova_radius < 3 && nova_radius != 2) {
        dead = 1;
        nova_radius = 0;
    }
}

void nova_seen(void)
{
    uint8_t r;

    if (nova_on && !nova_radius) {
        r = sun_radius();
        nova_radius = r;
    }
    nova_grow();
}
