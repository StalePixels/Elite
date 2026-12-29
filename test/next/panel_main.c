/* The panel alone, for test/panel/run.sh. A Lua probe writes the state of the
 * game before each case, at the write of 1 to `mark`, and reads the machine at
 * the write of 6. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "sprite/sprite.h"
#include "spooge.h"
#include "disk/disk.h"
#include "game/pages.h"
#include "game/parts.h"
#include "game/state.h"

uint8_t hidden_bank = L2_BANK_A;
volatile uint8_t mark;
uint8_t case_enters, case_draws;

#define PANEL(f) sp_far16(f, SP_BANK16(PANEL_BANK))

void flip(void)
{
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, hidden_bank);
    hidden_bank = hidden_bank == L2_BANK_A ? L2_BANK_B : L2_BANK_A;
}

/* Black in rows 0 to 127 of a buffer. */
static void view_clear(uint8_t l2_bank)
{
    uint8_t n;

    for (n = 0; n < 4; ++n) {
        sp_mmu_slot_map(3, l2_bank * 2 + n);
        memset((void *)0x6000, 0, 0x2000);
    }
    sp_mmu_slot_map(3, 11);
}

int main(void)
{
    uint8_t n;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_PANEL);
    load_palette(SET_GAME, RPC_SELECT_LAYER_2_PALETTE_0);
    /* No tilemap over the picture. */
    ZXN_NEXTREG(0x6B, 0);
    ZXN_NEXTREG(0x68, 0x80);
    IO_LAYER_2_CONFIG = 0x02;
    ZXN_NEXTREG(0x15, 0x01);
    view_clear(L2_BANK_A);
    view_clear(L2_BANK_B);
    PANEL(panel_setup);
    for (;;) {
        mark = 1;
        if (case_enters)
            PANEL(panel_enter);
        for (n = case_draws; n; --n) {
            mark = 2;
            PANEL(panel_draw);
            mark = 3;
            flip();
            mark = 4;
            PANEL(panel_sprites);
            mark = 5;
        }
        mark = 6;
    }
}
