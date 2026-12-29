/* The sound. The rules ask for one and go on; the copper plays it.
 *
 * Every sound is samples, made at the start (setup.c), of 8 bits, one for two
 * lines of the picture. Only the two beeps are a tone of the first AY chip.
 * Three short sounds can play together in the middle, and a long one plays at
 * the left and, a little later, at the right.
 */
#include <stdint.h>
#include <arch/zxn.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "game/pages.h"
#include "game/parts.h"
#include "game/state.h"
#include "sound/inside.h"

#define BEEP_STEPS 2

typedef struct {
    uint8_t tune;               /* its number and 1, or 0: free */
    uint16_t at;
    int16_t left;               /* below 0: in the silence behind it */
} voice_t;

#define VOICES 3
#define VOICE_LONG 3
static voice_t voices[VOICES + 1];

/* The voice of each bit of `sounds`. A sound waits for another one in its voice,
 * and is lost when the voice plays the same one. */
static const uint8_t voice_of[8] = { 0, 0, 0, 1, 2, 2, 1, 1 };

uint8_t sound_busy;
static volatile uint8_t ask_chirp, ask_beep;    /* the period of a beep */
uint8_t beep_period, lock_period;
static uint8_t beep_left;
static uint8_t running;         /* the list is not silent */
uint8_t samples_50, samples_60;

void ay(uint8_t reg, uint8_t value) __naked __z88dk_callee __preserves_regs(d,e,iyl,iyh)
{
    (void)reg;
    (void)value;
__asm
    pop hl
    ex (sp),hl                  ; h = value, l = reg
    ld bc,0xFFFD
    out (c),l
    ld b,0xBF
    out (c),h
    ret
__endasm;
}
/* The same in C:
void ay(uint8_t reg, uint8_t value)
{
    IO_FFFD = reg;
    IO_BFFD = value;
}
 */

static void start(uint8_t v, uint8_t n)
{
    voice_t *p = &voices[v];

    p->at = tune_at[n];
    p->left = tune_length[n];
    p->tune = n + 1;
}

void sound_frame(void)
{
    uint8_t bit, n, v;

    if (beep_left && !--beep_left)
        ay(8, 0);
    if (!(options & OPTION_SOUND)) {
        sounds = ask_chirp = ask_beep = 0;
        return;
    }
    if (ask_beep) {
        ay(0, ask_beep);
        ay(8, 15);
        beep_left = BEEP_STEPS;
        ask_beep = 0;
    }
    if (ask_chirp) {
        start(2, TUNE_CHIRP);
        ask_chirp = 0;
    }
    if (!sounds)
        return;
    if (sound_busy) {
        sounds = 0;
        return;
    }
    for (n = 0, bit = 1; bit; ++n, bit <<= 1) {
        if (!(sounds & bit))
            continue;
        v = voice_of[n];
        if (!voices[v].tune)
            start(v, n == 7 ? 6 : n);
        else if (voices[v].tune != (n == 7 ? 7 : n + 1))
            continue;
        sounds &= ~bit;
    }
}

#define AHEAD 12                /* entries between the beam and the first write */

/* Where in the list a sound starts. It stays there until there is silence. */
static void find_first(uint8_t n) __z88dk_fastcall
{
    uint8_t line = ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L) >> 1;

    if (ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H) & 1)
        line |= 0x80;
    line += AHEAD;
    if (line >= n)
        line -= n;
    send_first = line < n ? line : 0;
}

void sound_video(void)
{
    voice_t *p;
    uint8_t slot3, slot6, slot7, n, i, playing;
    uint16_t at;

    if (!(voices[0].tune | voices[1].tune | voices[2].tune | voices[VOICE_LONG].tune)) {
        running = 0;
        return;
    }
    n = ZXN_READ_REG(REG_PERIPHERAL_1) & 0x04 ? samples_60 : samples_50;
    send_tail = n - 128;
    if (!running) {
        running = 1;
        find_first(n);
    }
    slot3 = ZXN_READ_MMU3();
    slot6 = ZXN_READ_MMU6();
    slot7 = ZXN_READ_MMU7();
    ZXN_WRITE_MMU3(SOUND_PAGE);

    p = &voices[VOICE_LONG];
    if (p->tune) {
        at = p->at - LAG;
        send_map(SAMPLES_PAGE + (uint8_t)(at >> 13));
        at = 0xC000 + (at & 0x1FFF);
        send_from[0] = at + LAG;
        send_lane(LANE_LEFT);
        send_from[0] = at;
        send_lane(LANE_RIGHT);
        if (p->left <= -LAG)
            p->tune = 0;
        p->at += n;
        p->left -= n;
        if (p->left <= 0)
            sound_busy = 0;
    }

    playing = 0;
    for (p = voices, i = VOICES; i; --i, ++p) {
        if (!p->tune)
            continue;
        send_from[playing++] = 0xC000 + p->at;
        if (p->left <= 0)       /* this frame is the silence behind it */
            p->tune = 0;
        p->at += n;
        p->left -= n;
    }
    if (playing) {
        send_map(SAMPLES_PAGE);
        send_lane(playing - 1);
    }

    ZXN_WRITE_MMU3(slot3);
    ZXN_WRITE_MMU6(slot6);
    ZXN_WRITE_MMU7(slot7);
}

void sound_stop(void)
{
    uint8_t state = sp_irq_save(), slot3, i;

    for (i = 0; i != VOICES + 1; ++i)
        voices[i].tune = 0;
    sound_busy = sounds = ask_chirp = ask_beep = beep_left = 0;
    ay(8, 0);
    if (running) {
        running = 0;
        slot3 = ZXN_READ_MMU3();
        ZXN_WRITE_MMU3(SOUND_PAGE);
        send_from[0] = SILENCE;
        send_lane(0);
        send_from[0] = SILENCE;
        send_lane(LANE_LEFT);
        send_from[0] = SILENCE;
        send_lane(LANE_RIGHT);
        ZXN_WRITE_MMU3(slot3);
    }
    sp_irq_restore(state);
}

void sound_long(uint8_t n) __z88dk_fastcall
{
    uint8_t state;

    sound_stop();
    if (!(options & OPTION_SOUND))
        return;
    state = sp_irq_save();
    sound_busy = 1;
    start(VOICE_LONG, TUNE_LONG + n);
    sp_irq_restore(state);
}

void sound_beep(void)
{
    ask_beep = beep_period;
}

void sound_lock(void)
{
    ask_beep = lock_period;
}

void sound_chirp(void)
{
    ask_chirp = 1;
}

/* Interrupts are off. Needs the original's code in its pages, and the 48K ROM in
 * slot 0. */
void sound_setup(void)
{
    sp_far8(sound_make, SOUND_PAGE);
    sound_stop();
}
