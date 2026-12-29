/* The test program of the view. It draws when the test asks: the test writes the
 * state, then `ask`, and goes on when `done` is written. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "game/pages.h"
#include "game/parts.h"
#include "game/state.h"
#include "mem/mem.h"
#include "spooge.h"

volatile uint8_t ask, done, mark;
uint8_t nova_on, nova_radius;   /* the flight part has them in the game */

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_PANEL);
    load_palette(SET_GAME, RPC_SELECT_LAYER_2_PALETTE_0);
    sp_far16(view_setup, 2 * VIEW_BANK);
    ask = 0;
    done = 0xA5;
    for (;;) {
        while (!ask)
            ;
        mark = 1;
        switch (ask) {
        case 1: sp_far16(view_draw, 2 * VIEW_BANK); break;
        case 2: sp_far16(view_reset, 2 * VIEW_BANK); break;
        case 3: sp_far16(view_ring_draw, 2 * VIEW_BANK); break;
        case 4: sp_far16(view_title_draw, 2 * VIEW_BANK); break;
        }
        mark = 2;
        if (ask != 2)
            flip();
        ask = 0;
        done = 0x5A;
    }
}
