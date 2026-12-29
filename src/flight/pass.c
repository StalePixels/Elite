/* A pass of the rules, and what begins and ends a flight. */
#include <string.h>

#include "flight/inner.h"

static uint8_t scene;           /* passes that the death still shows */
static uint8_t cloak_beat;
static uint8_t warped;          /* the stars of an in-system jump come next */

void controls_reset(void)
{
    uint8_t i;

    rate_roll = rate_pitch = 0;
    rate_speed = 0x0C00;
    for (i = 0; i < 5; ++i)
        keys[i] = 0;
}

/* The key of our cloaking device works in every second pass. */
static void cloak_key(void)
{
    uint8_t k = keys[0] & 0x80;

    keys[0] &= 0x7F;
    if (--cloak_beat)
        return;
    cloak_beat = 2;
    if (!k || !(cmdr.missions & 0x40))
        return;
    if (!--cloak) {
        flash = 7;
        return;
    }
    /* A fault of the original: with too little energy, it stays on. */
    if (bank[2] < 0x28)
        return;
    cloak = 1;
    ships[SLOT_STATION].role &= ~ROLE_HOSTILE;
    angry = 0;
    flash = 15;
}

static void death_begin(void)
{
    uint8_t n;

    dead = 1;
    scene = 30;
    my_speed = 0;
    view = VIEW_FRONT;
    flash = 7;
    sounds |= SOUND_BURST;
    for (n = 0; n < SLOTS; ++n)
        ships[n].energy = 0;
    debris(TYPE_CANISTER);
    if (debris(TYPE_PLATE))
        debris(TYPE_PLATE);
    asks |= ASK_DEATH;
}

void pass_last(void)
{
    distances();
    if (dead)
        death_begin();
}

static void danger_near(void)
{
    if (others && danger != DANGER_FLASH && danger != DANGER_RED)
        danger = DANGER_YELLOW;
}

/* The tunnel of a jump leaves nothing of the old system. */
static void tunnel_out(void)
{
    tunnel_due = jump_kind = 0;
    controls_reset();
    ships_clear();
    if (witch) {
        ships[SLOT_STATION].energy = 0;
        thargoids();
    }
    nova_radius = 0;
    dust_next();
}

/* a -= b, for the two high bytes of a place. The last bit goes. */
static void place_less(coord_t *a, coord_t *b)
{
    uint16_t v = ((uint16_t)a->hi << 8) | HI(a->lo);
    uint8_t sign;

    v = sm_less(v, ((uint16_t)b->hi << 8) | HI(b->lo));
    sign = HI(v) & 0x80;
    v <<= 1;
    a->hi = HI(v) | sign;
    HI(a->lo) = LO(v);
}

/* The sun as it is from the station. */
static void sun_from_station(void)
{
    uint8_t n;

    for (n = 0; n < 3; ++n)
        place_less(sun + n, ships[SLOT_STATION].pos + n);
}

void pass_end(void)
{
    ships_pass();
    guns_and_ecm();
    if (tunnel_due)
        tunnel_out();
    if (any_ship)
        danger_near();
    cloak_key();
    missile_keys();
    if (pod_key()) {
        if (!witch) {
            asks |= ASK_DOCK;
            return;
        }
        sun_from_station();     /* in witchspace the pod has no home */
    }
    bomb_key();
    keys[3] &= 0x91;
    damage_and_recharge();
    pass_last();
}

/* The jump towards the planet or the sun. */
static void warp_one(coord_t *p)
{
    uint8_t was;

    p += 2;
    was = HI(p->lo);
    if (p->hi & 0x80) {
        HI(p->lo) = was + 0x20;
        if (was >= 0xE0 && !(++p->hi & 0x80)) {
            p->hi = 0x7F;
            p->lo = 0xFFFF;
        }
        return;
    }
    if (was >= 0x20) {
        HI(p->lo) = was - 0x20;
        return;
    }
    if (p->hi) {
        --p->hi;
        HI(p->lo) = was - 0x20;
        return;
    }
    p->hi = 0x80;
    p->lo = 0x2000 - p->lo;
}

static void warp(void)
{
    uint8_t k = keys[2] & 0x40;

    if (!k)
        return;
    keys[2] &= ~0x40;
    if (near_sun || near_planet || blocked || near_station)
        return;
    cloaked = 0;
    ships_clear();
    k = dust_turn & 1;
    dust_turn = (dust_turn >> 1) | (k ? 0x80 : 0);
    if (!k)
        pass_count = 1;
    asks |= ASK_WARP;
    warped = 1;
    warp_one(sun);
    warp_one(planet);
    warp_one(ships[SLOT_STATION].pos);
}

/* 1 when we are in the station, by ourselves or by the docking computer. */
static uint8_t dock_find(void)
{
    uint8_t k;

    if (dock_blocked)
        return 0;
    if (at_dock) {
        at_dock = 0;
        return 1;
    }
    k = keys[3] & 0x80;
    keys[3] &= 0x7F;
    if (!k || !near_planet || !cmdr.docker || !danger || jump_kind
        || (ships[SLOT_STATION].role & ROLE_HOSTILE))
        return 0;
    docker_on = 1;
    return 1;
}

static void bodies_move(void)
{
    turn_about_us(sun);
    turn_about_us(planet);
}

/* The station out of reach moves here. In reach, it is one of the ships. */
static void station_far_move(void)
{
    ship_t *s = ships + SLOT_STATION;

    if (near_station && s->energy)
        return;
    near_station = 0;
    ship_move(s);
    if (((s->pos[0].hi | s->pos[1].hi | s->pos[2].hi) & 0x7F) || (s->kind & KIND_LOST))
        return;
    near_station = 1;
    s->energy = 0xF0;
}

/* The long stars of an in-system jump leave this speed for the ships. */
static void warp_stars(void)
{
    if (!warped)
        return;
    warped = 0;
    my_speed = 0x10;
}

/* The scene after our death: the ships and pieces go on for 30 passes. */
static void death_pass(void)
{
    warp_stars();
    ships_pass();
    guns_and_ecm();
    if (!--scene)
        asks |= ASK_OVER;
}

static uint16_t high_of(const coord_t *p)
{
    return (uint16_t)(p->hi & 0x7F) << 8 | HI(p->lo);
}

#define WORK_DEATH 108          /* the scene of the death draws no panel */
#define WORK_WORLD 33           /* sun or planet */
#define WORK_LASER 90
#define WORK_HIT 72
static uint8_t rest;            /* of `work`, for the next pass */

static void world_work(const coord_t *p)
{
    uint8_t deep = view & 2 ? 0 : 2;
    uint16_t depth = high_of(p + deep);

    if (in_front(p) && depth > high_of(p + 1) && depth > high_of(p + 2 - deep))
        work += WORK_WORLD;
}

/* The time of this pass, as in the original. A screen waits for 8 steps. A view
 * takes as long as its drawing. A sound stops the original while it plays: that
 * of a laser and of a hit comes again in each pass of a fight, so it counts. The
 * others are a stop of one pass, and are left out. */
static void length_find(void)
{
    static const uint8_t views[4] = { 163, 116, 127, 127 };

    if (view > VIEW_RIGHT) {
        pass_length = 8;
        return;
    }
    work += rest + (scene ? WORK_DEATH : views[view]);
    if (!witch && !scene) {
        world_work(sun);
        world_work(planet);
    }
    if (sounds & SOUND_LASER)
        work += WORK_LASER;
    if (sounds & SOUND_HIT)
        work += WORK_HIT;
    rest = work % WORK_STEP;
    pass_length = work / WORK_STEP;
}

static void rules(void)
{
    if (scene) {
        death_pass();
        return;
    }
    dust_next();
    my_roll = HI(rate_roll);
    my_pitch = HI(rate_pitch);
    my_speed = HI(rate_speed);
    jump_keys();
    if (!witch) {
        if (dock_find()) {
            asks |= ASK_DOCK;
            return;
        }
        warp();
        bodies_move();
        station_far_move();
    }
    if (view > VIEW_RIGHT) {
        ships_pass();
        guns_and_ecm();
        danger_near();
        damage_and_recharge();
        nova_grow();
    } else {
        if (!witch)
            nova_seen();
        warp_stars();
    }
    if (count_down()) {
        asks |= ASK_JUMP;
        return;
    }
    talk_pass();
    if (view > VIEW_RIGHT)
        pass_last();
    else
        pass_end();
}

void *flight_pass(void)
{
    work = 0;
    rules();
    length_find();
    return 0;
}

/* --- The station ----------------------------------------------------------- */

void *flight_launch(void)
{
    ship_t *s = ships + SLOT_STATION;
    uint8_t n;

    danger = DANGER_GREEN;
    at_dock = 0;
    view = VIEW_FRONT;
    near_station = 1;
    cloak = jump_kind = 0;
    talk_clear();
    ours_reset();
    if (cmdr.nova) {
        nova_on = 1;
        flash = 2;
    }
    memset(planet, 0, sizeof(planet));
    planet[2].lo = 0x8000;
    planet[2].hi = 1;
    sun[2].hi ^= 0x80;
    memset(s, 0, 0x1B);
    s->pos[2].lo = 0x00F0;
    s->pos[2].hi = 0x80;
    HI(s->nose[2]) = HI(s->roof[1]) = HI(s->side[0]) = 0x7F;
    s->energy = 0xF0;
    ships_clear();

    /* The time in the tunnel: 37 passes, then 11 in which space moves. */
    my_speed = 7;
    for (n = 37; n; --n)
        talk_pass();
    for (n = 11; n; --n) {
        bodies_move();
        talk_pass();
        nova_seen();
    }
    controls_reset();
    return 0;
}

void *flight_dock(void)
{
    uint8_t n;

    view = VIEW_FRONT;
    sun_from_station();
    my_speed = 12;
    my_roll = my_pitch = 0;
    ecm_time = 0;
    cmdr.ecm &= 0x7F;
    countdown = jump_kind = 0;
    for (n = 48; n; --n)
        talk_pass();
    danger = danger_light = DANGER_DOCKED;
    controls_reset();

    dock_refused = !(ships[SLOT_STATION].roll & 0x80);
    return 0;
}

/* --- The start --------------------------------------------------------------- */

/* Bytes of the original to memory of this bank. */
static void take(void *to, uint16_t from, uint16_t n)
{
    uint8_t *d = to;

    while (n--)
        *d++ = orig_byte(from++);
}

void *flight_new_game(void)
{
    head_t *h = heads_at();
    uint8_t n;

    for (n = 0; n < TYPES; ++n)
        take(h + n, orig_word(0x6181 + 4 * (uint16_t)n), sizeof(head_t));
    for (n = 0; n < SLOTS; ++n)
        head_of[n] = h;
    take(ships, 0x6048, sizeof(ship_t));
    ships[SLOT_STATION].roll |= 0x80;
    for (n = 1; n < SLOTS; ++n)
        ships[n].energy = 0;
    take(&cmdr, 0xA910, sizeof(cmdr));
    take(messages, 0xA87F, sizeof(messages));
    talk_clear();
    memcpy(sun, cmdr.sun, sizeof(sun));
    chosen.x = cmdr.here[3];
    chosen.y = cmdr.here[1];
    witch = danger = nova_on = scooping = cloak = nova_radius = 0;
    my_roll = my_pitch = my_speed = 0;
    dead = scene = countdown = jump_kind = message_time = 0;
    warped = dock_blocked = tunnel_due = at_dock = bombing = pod_time = 0;
    ecm_time = cloaked = angry = asks = sounds = flash = danger_light = 0;
    near_station = 1;
    cloak_beat = 1;
    ours_reset();
    controls_reset();
    return 0;
}

/* --- The ship of the title ------------------------------------------------- */

#define TITLE_ROLL 0x94
#define TITLE_PITCH 0x8C
#define TITLE_FIRST 10          /* the ship of the first title: its drawing takes longer */

void *flight_title_ship(void)
{
    ship_t *s = ships + SLOT_OWN;
    uint8_t n;

    ship_make(SLOT_OWN, title_type - 1);
    pass_length = title_type == TITLE_FIRST ? 11 : 8;
    s->roll = s->pitch = 0xC0;
    s->pos[0].lo = s->pos[1].lo = 0;
    s->pos[2].lo = 0x0200;
    s->pos[2].hi = 0;
    s->speed = 0;
    s->flags &= ~SHIP_THINKS;
    for (n = 0; n < 9; ++n)
        HI(s->nose[n]) = orig_byte(0xF2C0 + n);
    return 0;
}

void *flight_title_turn(void)
{
    ship_t *s = ships + SLOT_OWN;

    turn_own(s->nose, TITLE_ROLL, TITLE_PITCH);
    ship_square(s);
    make_length(s->nose);
    make_length(s->roof);
    side_make(s);
    return 0;
}
