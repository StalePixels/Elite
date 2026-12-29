/* Inside the view. All of it is in its bank. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>
#include "motion/motion.h"
#include "shapes/shapes.h"

/* --- poly.asm: rows 0 to 127 of the picture are at 0x0000 to 0x7FFF -------- */
extern uint8_t poly_n, poly_colour, poly_xy[36];
void poly_begin(void);
void poly_fill(void);
void line_xy(void);
extern uint8_t *box_list, box_count;    /* 4 bytes a box: x0, y0, x1, y1 */
void boxes_clear(void);
extern int16_t disc_x;
extern uint8_t disc_top, disc_up, disc_down, disc_up_dy, disc_down_dy;
extern uint16_t disc_near, disc_far;
extern uint16_t disc_r;
extern uint8_t disc_first, disc_last, disc_page;
void disc_edges(void);
void disc_rows(void);
void disc_ring(void);

/* --- geom.asm: one ship ----------------------------------------------------- */
extern uint16_t g_ship;
extern int16_t g_pos[3];
extern uint8_t g_rot[9];
extern int8_t g_bits;
extern uint8_t g_marks, g_page, g_box[4];
extern int16_t g_corner[3];             /* result of corner_place */
extern int16_t *g_from;
extern int16_t g_target[3];
void ship_draw(void);
void gun_draw(void);
void point_place(void);
void corner_place(uint8_t vertex) __z88dk_fastcall;
void map_geometry(void);
void map_picture(void);

/* --- place.asm: the place of a thing, m_place, to words ------------------------- */
extern thing_t view_thing;           /* the one that is drawn, a copy */
#define m_place view_thing.place
#define m_axes view_thing.axes
extern int16_t m_words[3];
void place_words(int8_t right) __z88dk_fastcall;
uint8_t place_fit(void);
uint16_t screen_of(uint16_t size, uint16_t z) __z88dk_callee;

/* --- stars.asm ---------------------------------------------------------------- */
extern uint8_t stars[96], star_count, star_way, star_turn_back, *star_list;
extern uint16_t star_ahead, star_turn, star_slide, star_seed;
extern int16_t star_shift;
void stars_move(void);
void stars_draw(void);
void stars_clear(void);
uint16_t star_random(void);

/* map_geometry shows the ships at 0 (shapes/shapes.h) and MOVED at 0x2900. */

/* Colours 1 to 15 of Layer 2. tools/art/palette.py has the same list. */
#define INK_STAR 1              /* and 2, 3: darker */
#define INK_PLANET 4            /* to 7, dark to light */
#define INK_FIRE 8              /* to 12, red to white */
#define INK_BEAM 13
#define INK_SHOT 14
#define INK_GLASS 15
#define HULL(m) (16 + 4 * (m))

#endif
