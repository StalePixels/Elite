/* Explosions. The rules show one for a single pass. Here a ball of fire starts
 * in that pass at the size of the ship, grows, and burns out in most of a
 * second, with sparks. motion.c starts and moves them.
 */
#include <stdint.h>

#include "view/scene.h"

#define SPARKS 14

/* The ball, in 32nd parts of the ship: every fourth step. */
static const uint8_t ball[12] = { 26, 38, 48, 55, 58, 57, 53, 47, 39, 30, 20, 10 };
/* The ways of the sparks, 64 for 1. */
static const int8_t way[SPARKS][2] = {
    { 60, 8 }, { 42, -44 }, { 5, -52 }, { -30, -35 }, { -62, -14 }, { -48, 30 },
    { -12, 58 }, { 24, 38 }, { 34, -10 }, { 14, -30 }, { -40, -2 }, { -18, 24 },
    { 50, 40 }, { -44, -48 }
};

/* The four discs of the ball: its size of 16 parts, what goes away with age,
 * and the colour before and after the first half. */
static const uint8_t layer[4][4] = {
    { 16, 0, INK_FIRE + 1, INK_FIRE }, { 13, 3, INK_FIRE + 2, INK_FIRE + 1 },
    { 9, 4, INK_FIRE + 3, INK_FIRE + 2 }, { 7, 8, INK_FIRE + 4, INK_FIRE + 4 }
};

static void one(void)
{
    disc_t ball_of[4], *d = ball_of;
    int16_t all;
    uint8_t i, ink, size, age = view_thing.age, late = age > 23;
    const uint8_t *l = layer[0];

    if (!ball_at((uint16_t)view_thing.radius * 8))
        return;
    size = ball_place.r > 90 ? 90 : ball_place.r < 5 ? 5 : (uint8_t)ball_place.r;
    all = (uint16_t)(uint8_t)(ball[age >> 2]) * size >> 5;
    dirty(ball_place.x - all, ball_place.y - all, ball_place.x + all, ball_place.y + all);
    for (i = 0; i != 4; ++i, l += 4, ++d) {
        d->x = ball_place.x;
        d->r = (all * l[0] >> 4) - ((uint16_t)age * l[1] >> 3);
        d->y = ball_place.y - ((all - d->r) >> 2);
        d->ink = l[2 + late];
    }
    discs(ball_of, 4);
    /* the sparks go out and slow down */
    size = (uint16_t)(uint8_t)(late ? 72 + age : age * 4) * size >> 6;
    ink = INK_FIRE + 4 - (age >> 4);
    for (i = 0; i != SPARKS; ++i)
        spot(ball_place.x + ((int16_t)size * way[i][0] >> 5), ball_place.y + ((int16_t)size * way[i][1] >> 5),
             ink, age < 34);
}

void fire_draw(void)
{
    uint8_t i;

    for (i = THING_FIRE; i != THINGS; ++i) {
        thing_get(i);
        if (view_thing.type)
            one();
    }
}
