/* The tilemap, 40x32 in text mode: map at 0x4000 of bank 5, patterns at
 * 0x6000. Main memory; each call maps page 10 in MMU 2 and puts the old page
 * back. parts.h has tile_write and tile_fill. */
#ifndef TILES_H
#define TILES_H

#include <stdint.h>

/* The corner of the 32x24 characters that lie over Layer 2. */
#define TILE_COL 4
#define TILE_ROW 4

/* Another colour for the characters of a rectangle. */
void tile_colour(uint8_t col, uint8_t row, uint8_t w, uint8_t h, uint8_t colour);

#endif
