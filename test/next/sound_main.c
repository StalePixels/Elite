/* The sound alone, for test/sound/run.sh: plays every sound by itself, then
 * some together. `stage` says what plays, for the probe. `mark` is 1 before
 * the sound's work in the interrupt, 2 between its two parts and 3 after it. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "spooge.h"
#include "disk/disk.h"
#include "game/parts.h"
#include "game/state.h"

volatile uint8_t mark, stage;
volatile uint8_t steps;
static uint8_t sixth;
static uint8_t table_room[63];

static void on_frame(void)
{
    mark = 1;
    sound_video();
    mark = 2;
    if (sp_video_is_60hz() && ++sixth == 6) {
        sixth = 0;
        mark = 4;
        return;
    }
    sound_frame();
    ++steps;
    mark = 3;
}

static void wait(uint8_t n)
{
    n += steps;
    while (steps != n)
        ;
}

int main(void)
{
    uint8_t n, bit;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_PANEL);
    options = OPTION_SOUND;
    stage = 100;
    sound_setup();
    stage = 101;
    sp_irq_im2_on((void *)(((uint16_t)table_room + 31) & 0xFFE0), on_frame);
    for (n = 1, bit = 1; n != 8; ++n, bit <<= 1) {
        wait(3);
        stage = n;
        sounds = bit;
        wait(30);
    }
    stage = 8;
    sound_chirp();
    wait(15);
    for (n = 0; n != 4; ++n) {
        stage = 9 + n;
        sound_long(n);
        while (sound_busy)
            ;
        wait(5);
    }
    stage = 13;
    sound_beep();
    wait(6);
    stage = 14;
    sound_lock();
    wait(6);
    stage = 15;                     /* three together */
    sounds = SOUND_BURST | SOUND_HIT | SOUND_LASER;
    wait(20);
    stage = 16;                     /* the lower bit goes first */
    sounds = SOUND_MISSILE | SOUND_BURST;
    wait(50);
    stage = 17;                     /* stopped half way */
    sound_long(2);
    wait(20);
    sound_stop();
    stage = 18;
    wait(5);
    stage = 19;                     /* switched off */
    options = 0;
    sounds = 0x7F;
    sound_beep();
    sound_chirp();
    sound_long(0);
    wait(10);
    stage = 20;
    while (stage)
        ;
    return 0;
}
