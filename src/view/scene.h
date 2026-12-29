/* What the C files of the view share. view.h is for the assembly. */
#ifndef SCENE_H
#define SCENE_H

#include <stdint.h>
#include "view/view.h"

/* --- main.lst: from main memory into the pages of the view ----------------------- */
void shapes_load(void);
void motion_call(void *(*what)(void)) __z88dk_fastcall;

/* --- view.c ------------------------------------------------------------------- */
extern uint8_t eye;             /* the view that is drawn: VIEW_ */
void thing_get(uint8_t n);      /* thing = that of MOVED */
extern uint8_t view_parts, view_ahead;    /* those of MOVED, and our rates */
extern int8_t view_roll, view_pitch;
int16_t seen_x(void);           /* m_words as this view sees it */
int16_t seen_z(void);
int16_t size16(int16_t v) __z88dk_fastcall;
void dirty(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
void spot(int16_t x, int16_t y, uint8_t ink, uint8_t large);    /* 1 pixel or 2 x 2 */
void black(int16_t x, int16_t y, int16_t r);    /* clears the box of a disc now */
extern uint8_t view_buffer;          /* the one that is drawn, 0 or 1 */

typedef struct {
    int16_t x, y, r;            /* r to 511. 0 or less: none */
    uint8_t ink;
} disc_t;
/* Filled circles, cut by the view, each inside the one before. The first with no
 * radius ends the list, as n does. */
void discs(const disc_t *d, uint8_t n);

/* --- sky.c: stars, sun, planet, tunnels ----------------------------------------- */
void sky_reset(void);
void worlds_none(void);         /* the buffers are cleared: no old sun and planet */
void sky_draw(void);
/* Bit 0 for the sun and bit 1 for the planet: something in the buffer was drawn
 * over it, so it cannot stay for the next picture there. */
extern uint8_t world_hurt[2];
/* A box is drawn after sky_draw: marks the sun and the planet that it touches. */
void world_under(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
void sky_stars(void);          /* after sky_draw: they are behind it */
void sky_tunnel(void);
/* A ball of that radius at m_place, both 8 for 1. 0 when it is not in view. */
uint8_t ball_at(uint32_t radius);
extern disc_t ball_place;       /* its place on the screen */

/* --- fire.c: explosions ----------------------------------------------------------- */
void fire_draw(void);

#endif
