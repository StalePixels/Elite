/* The cells of the tilemap. tiles.h and game/parts.h have the calls. */
#include <stdint.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "game/parts.h"
#include "screens/tiles.h"

#define MAP_PAGE 10
#define KEEP 0xFF

static uint8_t *cell;

static uint8_t cells_open(uint8_t col, uint8_t row)
{
    uint8_t old = sp_mmu_slot_get(2);

    sp_mmu_slot_map(2, MAP_PAGE);
    cell = (uint8_t *)0x4000 + (((uint16_t)row * 40 + col) << 1);
    return old;
}

void tile_write(uint8_t col, uint8_t row, uint8_t code, uint8_t colour)
{
    uint8_t old = cells_open(col, row);

    cell[0] = code;
    cell[1] = colour << 1;
    sp_mmu_slot_map(2, old);
}

/* No pattern has the code KEEP: the characters stay. */
void tile_fill(uint8_t col, uint8_t row, uint8_t w, uint8_t h, uint8_t code, uint8_t colour)
{
    uint8_t old = cells_open(col, row), n;

    colour <<= 1;
    for (; h; --h) {
        for (n = w; n; --n) {
            if (code != KEEP)
                *cell = code;
            ++cell;
            *cell++ = colour;
        }
        cell += (uint8_t)(40 - w) << 1;
    }
    sp_mmu_slot_map(2, old);
}

void tile_colour(uint8_t col, uint8_t row, uint8_t w, uint8_t h, uint8_t colour)
{
    tile_fill(col, row, w, h, KEEP, colour);
}
