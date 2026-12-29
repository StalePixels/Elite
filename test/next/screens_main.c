/* Screens and title alone, for test/next/screens.sh. A Lua probe writes the
 * state of the game and the keys, then the number of a job, and reads the
 * tilemap when the job wants a key that is not there. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "spooge.h"
#include "game/pages.h"
#include "game/parts.h"
#include "game/state.h"
#include "screens/say.h"

#define SCREENS(f) sp_far16(f, SP_BANK16(SCREENS_BANK))
#define TITLE(f) sp_far16(f, SP_BANK16(TITLE_BANK))

uint8_t hidden_bank = L2_BANK_B;
uint8_t title_type;
volatile uint8_t job;           /* the probe sets it, and it goes back to 0 */
volatile uint8_t ready;
volatile uint8_t leave;         /* ends a job that goes on for ever */
volatile uint16_t frames, beeps;
uint8_t result;

void flip(void)
{
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, hidden_bank);
    hidden_bank = hidden_bank == L2_BANK_A ? L2_BANK_B : L2_BANK_A;
}

void frame_wait(void)
{
    while (ZXN_READ_REG(0x1F) != 200)
        ;
    while (ZXN_READ_REG(0x1F) == 200)
        ;
    ++frames;
}

void sound_beep(void)
{
    ++beeps;
}

void sound_chirp(void)
{
    ++beeps;
}

static void steps(void *(*f)(void))
{
    while (!leave) {
        frame_wait();
        sp_far16(f, SP_BANK16(SCREENS_BANK));
    }
}

static void do_job(uint8_t n)
{
    switch (n) {
    case 1:
        SCREENS(galaxy_start);
        SCREENS(screen_open);
        steps(screen_step);
        break;
    case 2:                     /* in flight: over a black picture */
        SCREENS(galaxy_start);
        say(SAY_BACK, BACK_CHART, 0);
        SCREENS(screen_clear);
        steps(screen_flight_text);
        break;
    case 3:
        say(SAY_BACK, BACK_CHART, 0);
        TITLE(title_open);
        while (!leave) {
            frame_wait();
            result = (uint8_t)(uint16_t)TITLE(title_step);
            if (result == TITLE_START)
                break;
        }
        break;
    case 4:
        result = (uint8_t)(uint16_t)TITLE(title_file_menu);
        break;
    case 5:
        SCREENS(screen_offer);
        break;
    case 6:
        SCREENS(screen_won);
        break;
    case 7:
        SCREENS(screen_end);
        break;
    case 8:
        SCREENS(screen_docked_jump);
        break;
    case 9:
        TITLE(title_pause);
        break;
    }
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_PANEL);
    load_palette(SET_GAME, RPC_SELECT_LAYER_2_PALETTE_0);
    key_char = 0xFF;
    SCREENS(screen_setup);
    IO_LAYER_2_CONFIG = 0x02;
    ZXN_NEXTREG(0x68, 0x80);
    ZXN_NEXTREG(0x4A, 0);
    ZXN_NEXTREG(0x4B, 0xE3);
    /* Sprites, then the tilemap, then Layer 2. */
    ZXN_NEXTREG(0x15, 0x09);
    for (;;) {
        ready = 1;
        while (!job)
            ;
        ready = 0;
        leave = 0;
        do_job(job);
        job = 0;
    }
}
