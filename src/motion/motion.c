/* Page 24: where everything is between two passes of the rules.
 *
 * `to` is the state after the next pass, worked out as the rules do it from the
 * state and our turn rates of this moment. `from` is what the last picture of
 * the pass before went to. The rules round, and a ship can decide to turn, so
 * the new state can be a little away from that: starting from `from` hides it,
 * and nothing jumps at a pass.
 */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "flight/motion.h"
#include "game/pages.h"
#include "game/state.h"
#include "motion/inside.h"
#include "motion/motion.h"
#include "shapes/shapes.h"

/* More than this between a guess and the new state is another thing, or a jump. */
#define NEAR_PLACE 600
#define NEAR_WORLD 40000

#define FIRE_LIFE 44            /* steps */

typedef struct {
    int32_t from[3], to[3];     /* at the start and at the end of this pass */
    int8_t axes[9], axes_to[9]; /* nose, roof, side */
    uint8_t type;               /* 0: nothing is known of it */
    uint8_t age, radius;        /* of an explosion */
} track_t;
track_t tracks[THINGS];
static uint8_t new_pass;        /* passes since the last picture, 0 to 3, or 255 */
static uint8_t parts_gone;      /* of a pass, since the last picture */
static uint8_t steps_gone;      /* the same in 1/50 s */
static uint8_t old_pass, old_step, old_part, old_length;
static uint8_t changed;         /* our rates are not those of the last picture */
static uint8_t burns;           /* slots that have started an explosion, a bit each */

static int8_t rate(uint16_t r)
{
    uint8_t h = r >> 8;

    return h & 0x80 ? -(int8_t)(h & 0x7F) : h;
}

static void time_read(void)
{
    uint8_t pass, step, part;
    int8_t roll = rate(rate_roll), pitch = rate(rate_pitch);
    uint8_t ahead = 2 * ((uint8_t)(rate_speed >> 8) + 1);

    do {
        pass = pass_count;
        step = pass_step;
    } while (pass != pass_count);
    if (step > pass_length)
        step = pass_length;
    part = pass_part(step);
    if (new_pass != 255) {
        new_pass = old_pass - pass;     /* it counts down */
        if (new_pass > 3)
            new_pass = 255;
    }
    if (new_pass == 255) {
        steps_gone = 1;
        parts_gone = PASS_PARTS / 8;
    } else if (!new_pass && step < old_step) {
        steps_gone = parts_gone = 0;    /* the clock began again */
    } else {
        steps_gone = step - old_step;
        if (new_pass)
            steps_gone += old_length + (new_pass - 1) * pass_length;
        parts_gone = new_pass * PASS_PARTS + part - old_part;
    }
    old_pass = pass;
    old_step = step;
    old_part = part;
    old_length = pass_length;
    changed = new_pass || roll != m_roll || pitch != m_pitch || ahead != m_ahead;
    m_roll = roll;
    m_pitch = pitch;
    m_ahead = ahead;
    m_part = part;
}

static uint8_t type_of(uint16_t shape)
{
    uint8_t i;

    for (i = 19; i; --i)
        if (LIST->from[i] == shape)
            break;
    return i;
}

/* `from` is the old guess and `to` the new state. Starts from the guess if that
 * is near, else from the state. */
static void join(track_t *t, uint8_t axes)
{
    m_limit = axes ? NEAR_PLACE : NEAR_WORLD;
    if (new_pass != 1 || !t->type || !near_place(t->from)
        || (axes && !near_axes(t->axes)))
        memcpy(t->from, t->to, sizeof t->to);
    else if (axes)
        memcpy(t->axes, t->axes_to, 6);
}

static int8_t axis(uint16_t v)
{
    uint8_t h = v >> 8;

    return h & 0x80 ? -(int8_t)(h & 0x7F) : h;
}

static void axes_of(int8_t *to, const uint16_t *from)
{
    uint8_t i;

    for (i = 9; i; --i)
        *to++ = axis(*from++);
}

static int8_t counter(uint8_t c, int8_t turn)
{
    if (!(c & 0x80) && !(c & 0x0F))
        return 0;
    return c & 0x40 ? -turn : turn;
}

/* The way of a ship in the pass, along its nose, rounded up. */
static void go(track_t *t, const ship_t *s)
{
    int16_t v = s->speed, top;
    uint8_t i, d;
    int8_t n;

    if (s->accel) {
        v = (uint8_t)(s->speed + s->accel);
        if (v & 0x80)
            v = 0;
        top = LIST->top[t->type];
        if (s->role & ROLE_FAST)
            top *= 4;
        if (v > top)
            v = top;
    }
    v &= 63;                    /* the rules use 6 bits of it */
    if (!v)
        return;
    for (i = 0; i != 3; ++i) {
        n = t->axes_to[i];
        d = (uint16_t)((uint8_t)(n < 0 ? -n : n) * (uint8_t)v + 63) >> 6;
        t->to[i] += n < 0 ? -(int16_t)d : (int16_t)d;
    }
}

static void sky_track(track_t *t, const coord_t *from)
{
    if (!changed)
        return;
    if (new_pass) {
        memcpy(t->from, t->to, sizeof t->to);
        place_of(t->to, from);
        join(t, 0);
        t->type = 1;
    } else {
        place_of(t->to, from);
    }
    turn_place(t->to);
}

static void ship_track(track_t *t, const ship_t *s)
{
    if (!s->energy || !s->shape) {
        t->type = 0;
        return;
    }
    if (new_pass || !t->type) {
        uint8_t type = type_of(s->shape);

        if (type != t->type)
            t->type = 0;
        memcpy(t->from, t->to, sizeof t->to);
        place_of(t->to, s->pos);
        axes_of(t->axes, s->nose);
        join(t, 1);
        t->type = type;
    } else if (changed) {
        place_of(t->to, s->pos);
    } else {
        return;
    }
    axes_of(t->axes_to, s->nose);
    if (s->flags & (SHIP_HIT | SHIP_BURNS))
        return;                 /* it does not move any more */
    turn_place(t->to);
    turn_axes(t->axes_to);
    m_own_roll = counter(s->roll, MOTION_OWN_ROLL);
    m_own_pitch = counter(s->pitch, MOTION_OWN_PITCH);
    roll_axes(t->axes_to);
    go(t, s);
}

static void tracks_move(void)
{
    uint8_t i;

    for (i = 0; i != SLOTS; ++i)
        ship_track(&tracks[i], &ships[i]);
    sky_track(&tracks[THING_SUN], sun);
    sky_track(&tracks[THING_PLANET], planet);
}

static void track_ride(track_t *t)
{
    if (!changed)
        return;
    if (new_pass)
        memcpy(t->from, t->to, sizeof t->to);
    else
        memcpy(t->to, t->from, sizeof t->to);
    turn_place(t->to);
}

/* The title turns its ship by the rules' own pass, so a new pass is when the
 * axes in the slot have changed. */
static void track_title(void)
{
    static uint16_t was[6];
    track_t *t = &tracks[SLOT_OWN];
    const ship_t *s = &ships[SLOT_OWN];
    uint8_t type = type_of(s->shape);

    if (t->type == type && !memcmp(was, s->nose, sizeof was))
        return;
    memcpy(was, s->nose, sizeof was);
    if (t->type != type)
        t->type = 0;
    new_pass = 1;
    memcpy(t->from, t->to, sizeof t->to);
    place_of(t->to, s->pos);
    axes_of(t->axes, s->nose);
    join(t, 1);
    t->type = type;
    axes_of(t->axes_to, s->nose);
    m_own_roll = -20;
    m_own_pitch = -12;
    roll_axes(t->axes_to);
}

/* An explosion starts in the pass that the rules show it, where the last picture
 * had the ship, and then only our own motion moves it. */
static void fire_start(uint8_t slot)
{
    uint8_t i, bit = 1 << slot;
    track_t *t = &tracks[slot], *f = &tracks[THING_FIRE], *old = f;

    if (!(ships[slot].flags & (SHIP_HIT | SHIP_BURNS)) || !t->type) {
        burns &= ~bit;
        return;
    }
    if (burns & bit)
        return;
    burns |= bit;
    for (i = FIRES; i; --i, ++f) {
        if (!f->age) {
            old = f;
            break;
        }
        if (f->age > old->age)
            old = f;
    }
    memcpy(old, t, sizeof(track_t));
    memcpy(old->to, old->from, sizeof old->to);
    old->age = 1;
    old->radius = ((shape_t *)LIST->at[t->type])->radius;
}

/* What the view needs of it all. */
static void put_moved(uint8_t first, uint8_t n)
{
    track_t *t = tracks + first;
    thing_t *to = MOVED->things + first;

    MOVED->parts = parts_gone;
    MOVED->roll = m_roll;
    MOVED->pitch = m_pitch;
    MOVED->ahead = m_ahead;
    for (; n; --n, ++t, ++to) {
        to->type = t->type;
        if (!t->type)
            continue;
        to->age = t->age;
        to->radius = t->radius;
        mix_place(t->from);
        memcpy(to->place, m_place, sizeof m_place);
        if (first == THING_SUN)
            continue;
        mix_axes(t->axes);
        cross_axes();
        memcpy(to->axes, m_axes, sizeof m_axes);
    }
}

static uint8_t slots[2];

static void open(void)
{
    slots[0] = ZXN_READ_REG(REG_MMU0);
    slots[1] = ZXN_READ_REG(REG_MMU1);
    ZXN_WRITE_MMU0(SHAPES_PAGE);
    ZXN_WRITE_MMU1(VIEW_TABLES_PAGE);
}

static void *close(void)
{
    ZXN_WRITE_MMU0(slots[0]);
    ZXN_WRITE_MMU1(slots[1]);
    if (new_pass == 255)
        new_pass = 0;
    return 0;
}

void *motion_none(void)
{
    uint8_t i;

    for (i = 0; i != THINGS; ++i)
        tracks[i].type = tracks[i].age = 0;
    burns = 0;
    new_pass = 255;
    return 0;
}

void *motion_flight(void)
{
    uint8_t i;
    track_t *f = &tracks[THING_FIRE];

    open();
    time_read();
    tracks_move();
    for (i = 0; i != SLOTS; ++i)
        fire_start(i);
    for (i = FIRES; i; --i, ++f)
        if (f->type)
            track_ride(f);
    put_moved(0, SLOTS);
    put_moved(THING_SUN, 2 + FIRES);
    for (i = FIRES, f = &tracks[THING_FIRE]; i; --i, ++f)
        if (f->type) {
            f->age += steps_gone;
            if (f->age >= FIRE_LIFE)
                f->type = f->age = 0;
        }
    return close();
}

void *motion_title(void)
{
    open();
    time_read();
    track_title();
    put_moved(SLOT_OWN, 1);
    return close();
}
