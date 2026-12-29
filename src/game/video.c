/* Layer 2 as a whole. video.h has the calls. */
#include <stdint.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "mem/mem.h"
#include "spooge.h"
#include "game/pages.h"
#include "game/parts.h"
#include "game/video.h"

#define CLEAR 0xE3
#define FLASH_PICTURES 6

static uint8_t flash_left;

static void space_colour(uint8_t rgb) __z88dk_fastcall
{
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);     /* Layer 2, first palette */
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    ZXN_NEXTREGA(REG_PALETTE_VALUE_8, rgb);
}

void video_setup(void)
{
    load_palette(SET_GAME, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_NEXTREG(REG_LAYER_2_RAM_BANK, L2_BANK_A);
    hidden_bank = L2_BANK_B;
    ZXN_NEXTREG(REG_ULA_CONTROL, 0x80);         /* no ULA */
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0);
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, CLEAR);
    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, CLEAR);
    /* Sprites on, the first sprite in front; sprites, tilemap, Layer 2. */
    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x49);
}

void video_black(void)
{
    uint8_t old = sp_mmu_slot_get(2), n;

    for (n = 0; n != 6; ++n) {
        sp_mmu_slot_map(2, 2 * L2_BANK_A + n);
        sp_dma_fill(SP_PTR(0x4000), 0x2000, 0);
        sp_mmu_slot_map(2, 2 * L2_BANK_B + n);
        sp_dma_fill(SP_PTR(0x4000), 0x2000, 0);
    }
    sp_mmu_slot_map(2, old);
    IO_LAYER_2_CONFIG = IL2C_SHOW_LAYER_2;
}

void video_flash(uint8_t n) __z88dk_fastcall
{
    flash_left = FLASH_PICTURES;
    space_colour(n == 2 ? 0x60 : n == 15 ? 0x4B : n == 7 ? 0x49 : 0x6E);
}

void video_flash_step(void)
{
    if (flash_left && !--flash_left)
        space_colour(0);
}
