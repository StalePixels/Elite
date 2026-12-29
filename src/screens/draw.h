/* The grounds behind the texts, in the hidden buffer of Layer 2. The program
 * is in a bank, so each call maps the page it needs in MMU 2 and puts page 10
 * back. The stack and the interrupt are above 0x8000. */
#ifndef DRAW_H
#define DRAW_H

#include <stdint.h>

/* Indexes of the set `game`, as SCREENS in tools/art/palette.py has them. */
#define COL_GROUND 192
#define COL_BAND 193
#define COL_BOX 194
#define COL_EDGE 195
#define COL_BAR 196             /* 4 shades, dark to light */
#define COL_BAR_2 197
#define COL_RULE 200
#define COL_RULE_2 201
#define COL_GRID 202
#define COL_FUEL 203
#define COL_REACH 204           /* inside the circle of the fuel */
#define COL_STAR 205            /* 8, by economy */
#define COL_YELLOW 210
#define COL_WORLD 213           /* 4 shades */
#define COL_RED 217
#define COL_RED_2 218
#define COL_RED_3 219
#define COL_VIOLET 220
#define COL_VIOLET_2 221
#define COL_VIOLET_3 222
#define COL_LIGHT 223           /* white */

/* The window that dots, circles and discs stay in: rows from top to bottom. */
extern uint8_t clip_top, clip_bottom;

void draw_box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour);  /* w 0: 256 */
void put_dot(int16_t x, int16_t y, uint8_t colour);
void circle(int16_t x, int16_t y, uint8_t r, uint8_t colour);
void put_disc(int16_t x, int16_t y, uint8_t r, uint8_t colour);

void panel(uint8_t row, uint8_t h);     /* a box around rows of text, h pixels high */
void back_draw(uint8_t style);  /* BACK_ of say.h: all 192 rows */

#endif
