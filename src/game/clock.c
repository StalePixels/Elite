/* The clock. clock.h says what it gives. At 60 Hz, 5 of 6 interrupts are a
 * step, so everything that counts steps has the speed of 50 Hz. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "irq/irq.h"
#include "game/clock.h"
#include "game/parts.h"
#include "game/state.h"

volatile uint8_t clock_frames;
volatile uint16_t clock_steps;
uint8_t clock_flies;

static uint8_t at_60, sixth;
static uint8_t table_room[63];          /* 32 bytes of it start at a multiple of 32 */

static void on_frame(void)
{
    sound_video();              /* in every interrupt: its time is that of the beam */
    ++clock_frames;
    if (at_60 && ++sixth == 6) {
        sixth = 0;
        return;
    }
    ++clock_steps;
    controls_frame();
    if (clock_flies)
        ++pass_step;
    sound_frame();
}

uint16_t clock_now(void)
{
    uint16_t now;

    intrinsic_di();
    now = clock_steps;
    intrinsic_ei();
    return now;
}

void clock_restart(void)
{
    clock_flies = 1;
    pass_step = 0;
}

uint8_t clock_pass_due(void)
{
    if (pass_step < pass_length)
        return 0;
    intrinsic_di();
    pass_step -= pass_length;
    intrinsic_ei();
    return 1;
}

void clock_start(void)
{
    at_60 = sp_video_is_60hz();
    sp_irq_im2_on((void *)(((uint16_t)table_room + 31) & 0xFFE0), on_frame);
}

void frame_wait(void)
{
    uint8_t now = (uint8_t)clock_steps;

    while ((uint8_t)clock_steps == now)
        ;
}
