/* What the view needs in main memory: the two buffers of Layer 2, and the way
 * to its two pages of code. */
#include <stdint.h>
#include <arch/zxn.h>

#include "game/pages.h"
#include "game/parts.h"
#include "mem/mem.h"
#include "shapes/shapes.h"

uint8_t hidden_bank = L2_BANK_B;
uint8_t ring_kind;              /* the loop sets these two */
uint16_t ring_time;

/* Waits for the bottom of the picture, so that no frame shows both buffers.
 * Right after frame_wait there is no wait. */
void flip(void)
{
    while (!(ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H) & 1)
           && ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L) < 192)
        ;
    ZXN_WRITE_REG(REG_LAYER_2_RAM_BANK, hidden_bank);
    hidden_bank = hidden_bank == L2_BANK_A ? L2_BANK_B : L2_BANK_A;
}

void shapes_load(void)
{
    sp_far8(shapes_make, SHAPES_CODE_PAGE);
}

void motion_call(void *(*what)(void)) __z88dk_fastcall
{
    sp_far8(what, MOTION_PAGE);
}
