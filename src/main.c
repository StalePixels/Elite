/* Start-up, then the game. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "spooge.h"
#include "flight/flight.h"
#include "game/clock.h"
#include "game/loop.h"
#include "game/pages.h"
#include "game/parts.h"
#include "game/state.h"
#include "game/video.h"

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    /* The loading screen shows while the parts make their tables. */
    load_group(GROUP_PANEL);
    controls_setup();
    key_char = 0xFF;
    sound_setup();
    sp_far16(view_setup, SP_BANK16(VIEW_BANK));
    video_black();
    video_setup();
    sp_far16(panel_setup, SP_BANK16(PANEL_BANK));
    sp_far16(screen_setup, SP_BANK16(SCREENS_BANK));
    clock_start();
    game_run();
    return 0;
}
