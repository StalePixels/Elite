/* Inside the panel. */
#ifndef PANEL_H
#define PANEL_H

#include <stdint.h>

#include "game/state.h"

/* The first index of each ramp of the set `game`, as tools/art/palette.py has
 * them. A ramp has 4 shades from dark to light. */
#define RAMP_GREEN 144
#define RAMP_YELLOW 148
#define RAMP_RED 152
#define RAMP_BLUE 156
#define RAMP_AMBER 160
#define RAMP_OFF 164
#define COL_DIAL 168            /* the ground of a dial */
#define COL_SHADOW 169
#define COL_DIAL_POD 170        /* the ground when an escape pod is fitted */
#define RAMP_LABEL 172          /* 3 shades */
#define COL_CLEAR 0xE3

/* While the panel is drawn, its 64 rows of one buffer are at 0x4000 (MMU 2
 * and 3): the pixel at column x of row y is at y * 256 + x from there. */
#define PANEL_AT(x, y) (0x4000 + ((uint16_t)(y) << 8) + (x))

/* blit.asm. run_draw draws run_n columns of 5 rows from run_at; the colour of
 * a row is run_ramp and its byte of run_shades. 0 columns draw nothing. */
extern uint16_t run_at;
extern uint8_t run_n, run_ramp;
extern const uint8_t *run_shades;
void run_draw(void) __preserves_regs(iyl,iyh);

/* Copies stamp_h rows of stamp_w bytes to the panel, all but COL_CLEAR. */
extern uint16_t stamp_at;
extern const uint8_t *stamp_from;
extern uint8_t stamp_w, stamp_h;
void stamp_draw(void) __preserves_regs(iyl,iyh);

/* A ship on the scanner. */
typedef struct {
    int16_t x, y, z;            /* 256 for a pixel */
    uint8_t slice;              /* its colour, bits 4 to 7 */
    uint8_t shows;
} blip_t;

/* Puts a ship on the scanner: 0 when it is too far away, else 1 and x, y and z
 * of blip_to: 3/4 of x, 5/16 of y and z. */
extern blip_t *blip_to;
uint8_t blip_scale(const ship_t *ship) __z88dk_fastcall __preserves_regs(iyl,iyh);

/* Writes sprites 0 to 23 for the 8 ships from blip_first. The turns since the
 * last pass are turn_x (x less y * turn_x), turn_y (y plus x * turn_y / 8) and
 * turn_z (y plus z * turn_z / 8, z less y * turn_z / 8), with the other factor
 * in whole pixels. */
extern const blip_t *blip_first;
extern int8_t turn_x, turn_y, turn_z;
void scanner_place(void) __preserves_regs(iyl,iyh);

/* Sends the attributes of all sprites of the panel. */
void sprites_send(void) __preserves_regs(iyl,iyh);

/* scope.c: scanner, compass and sights, all of them sprites. */
#define SPRITES 29              /* the sprites 0 to 28 */
extern uint8_t sprite_bytes[SPRITES * 5];
void scope_setup(void);         /* patterns, colours and clip window */
void scope_enter(void);         /* the next scope_draw starts anew */
void scope_draw(void);          /* works out sprite_bytes */

#endif
