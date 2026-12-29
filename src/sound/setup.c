/* The start of the sound: all samples, made once. This code runs in SOUND_PAGE,
 * at 0xC000, by sp_far8. It maps slot 7 and slot 3 and puts them back.
 *
 * The original writes 0 or 1 to the speaker and waits, again and again. Each
 * routine here goes through the same waits in the original's T-states, and adds
 * up how long the speaker is on in each sample period. Counts, delays and steps
 * are read from the original's code; docs/map.md has the addresses. The noise
 * is the bytes of the 48K ROM, in slot 0.
 */
#include <stdint.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "game/orig.h"
#include "game/pages.h"
#include "sound/inside.h"

#pragma codeseg BANK_32_L
#pragma constseg BANK_32_L

#define FRAME_T 69888UL         /* of the original's interrupt */
#define ROM(a) (*(const uint8_t *)(a))

/* What a sound is made from. */
#define NOISE 0                 /* a step in each interrupt */
#define ROAR 1                  /* noise, one step right behind the other */
#define TONES 2
#define SWEEP 3
#define CHIRP 4

typedef struct {
    uint8_t kind;
    uint16_t step;              /* where the original has: the step of the delay */
    uint16_t count;             /* writes or pulses in a step */
    uint16_t start;             /* steps, then the first delay */
    uint8_t swing;              /* loudness, of 256 */
    uint8_t fade;               /* what each step takes off it */
    uint8_t body;               /* 1: with more of the low tones */
} recipe_t;

/* The first seven can sound together, one of 0 to 2, one of 3 and 6, and one of
 * 4 and 5. Their swings then add up to no more than a DAC has. */
static const recipe_t recipes[TUNES] = {
    { NOISE, 0x9182, 0x9189, 0x918B, 124, 5, 1 },       /* energy bomb */
    { NOISE, 0x917E, 0x9189, 0x918B, 124, 6, 0 },       /* missile */
    { NOISE, 0x91A1, 0x9189, 0x918B, 124, 8, 1 },       /* explosion */
    { TONES, 0,      0x90F8, 0x9168, 78, 0, 0 },        /* hit */
    { SWEEP, 0x914B, 0x9137, 0x914D, 80, 16, 0 },       /* laser */
    { SWEEP, 0x9152, 0x9137, 0x9154, 80, 0, 0 },        /* E.C.M. */
    { TONES, 0x9164, 0x90F8, 0x9161, 78, 0, 0 },        /* we are hit */
    { CHIRP, 0x9014, 0x9010, 0x900A, 80, 0, 0 },        /* pause */
    { ROAR,  0x91AB, 0x91AC, 0x91AE, 150, 1, 1 },       /* launch */
    { ROAR,  0x91B3, 0x91B4, 0x91B6, 150, 4, 1 },       /* docking */
    { ROAR,  0x91C1, 0x91C2, 0x91C4, 150, 4, 1 },       /* hyperspace */
    { ROAR,  0x91A1, 0x90DE, 0x90E6, 170, 20, 1 },      /* death */
};

uint16_t tune_at[TUNES];
uint16_t tune_length[TUNES];

static uint16_t period;
static uint8_t *out;            /* in slot 7 */
static uint8_t out_page;
static uint8_t level;           /* 0 to 8: bit 4 of the port is 7, bit 3 is 1 */
static uint8_t whole;           /* a sample with this level all the time */
static uint16_t sum, left;      /* of the sample that is being made */
static uint32_t spent;          /* T-states of this step */
static uint8_t swing, rest, body, low;

static void put(uint8_t v) __z88dk_fastcall
{
    *out = v;
    if (!++out) {
        out = SP_PTR(0xE000);
        sp_mmu_slot_map(7, ++out_page);
    }
}

/* v: 0 to 228 */
static void sample(uint8_t v) __z88dk_fastcall
{
    if (body) {
        low = low - (low >> 2) + (v >> 2);
        v = (v >> 1) + (low >> 1);
    }
    put(rest + (uint8_t)((uint16_t)(v * swing) >> 8));
}

static void speaker(uint8_t port) __z88dk_fastcall
{
    level = (port & 0x10 ? 7 : 0) + (port & 0x08 ? 1 : 0);
    whole = (uint8_t)((level * period) >> 4);
}

static void hold(uint16_t t) __z88dk_fastcall
{
    spent += t;
    if (t < left) {
        left -= t;
        sum += t * level;
        return;
    }
    sample((uint8_t)((sum + left * level) >> 4));
    t -= left;
    while (t >= period) {
        sample(whole);
        t -= period;
    }
    left = period - t;
    sum = t * level;
}

static void loudness(uint8_t v) __z88dk_fastcall
{
    swing = v;
    rest = REST - (uint8_t)((uint16_t)(v * (uint8_t)114) >> 8);
}

/* The speaker stays as it is until the next interrupt. */
static void frame_end(void)
{
    while (spent >= FRAME_T)
        spent -= FRAME_T;
    spent = FRAME_T - spent;
    while (spent > 0x8000) {
        spent -= 0x8000;
        hold(0x8000);
        spent -= 0x8000;
    }
    hold((uint16_t)spent);
    spent = 0;
}

static void pulse(uint16_t on, uint16_t off)
{
    speaker(0x10);
    hold(on);
    speaker(0);
    hold(off);
}

/* A delay loop of n turns; 0 is 256. */
static uint16_t turns(uint8_t n) __z88dk_fastcall
{
    return (uint16_t)(uint8_t)(n - 1) * 13 + 13;
}

static void make(const recipe_t *r) __z88dk_fastcall
{
    const uint8_t *noise = &ROM(orig_word(0x918E));
    uint8_t step = orig_byte(r->step ? r->step : 0x91A1);
    uint8_t count = orig_byte(r->count), steps, delay, n;
    uint8_t loud = r->swing;
    uint16_t t;

    steps = orig_byte(r->start);
    delay = orig_byte(r->start + 1);
    body = r->body;
    low = 0;
    sum = 0;
    left = period;
    spent = 0;
    speaker(0);
    loudness(loud);
    if (r->kind == CHIRP)
        delay = 0;
    if (r->kind == TONES) {
        noise = &ROM((uint16_t)steps << 8);
        noise += orig_byte(0x9174);
        steps = 1;
    } else if (r->kind == SWEEP) {
        steps = delay;          /* the high byte: the low one is the period, 0 */
        delay = 0;
    }
    for (;;) {
        n = count;
        switch (r->kind) {
        case TONES:
            do {
                delay = ROM(noise);
                noise = (const uint8_t *)(((uint16_t)noise & 0xFF00) | (uint8_t)((uint8_t)(uint16_t)noise + 1));
                /* one of them halves twice, the other adds and halves */
                delay = r->step ? (uint8_t)(delay + step) >> 1 : delay >> 2;
                t = turns(delay);
                pulse(t + 14, t + 64);
            } while (--n);
            break;
        case SWEEP:
            delay = delay * 2 + step;
            t = turns(delay);
            do {
                pulse(t + 14, t + 33);
            } while (--n);
            break;
        case CHIRP:
            do {
                delay = delay * 2 + step;
                t = turns(delay);
                pulse(t + 18, t + 52);
            } while (--n);
            break;
        default:
            t = turns(delay) + 46;
            do {
                speaker(*noise++);
                hold(t);
            } while (--n);
            delay += step;
            if (r->kind == ROAR)
                hold(157);
        }
        if (!--steps) {
            /* a noise that ends with a long delay goes on with that of the
             * death */
            if (r->kind > ROAR || !(delay & 0x80))
                break;
            count = orig_byte(0x90DE);
            noise = &ROM(orig_word(0x90E3));
            steps = orig_byte(0x90E6);
            delay = orig_byte(0x90E7);
        }
        if (r->kind != ROAR)
            frame_end();
        if (loud > r->fade + 40)
            loud -= r->fade;
        loudness(loud);
    }
}

static void tunes_make(void)
{
    uint8_t old = sp_mmu_slot_get(7), i;
    uint16_t at, n;

    out = SP_PTR(0xE000);
    out_page = SAMPLES_PAGE;
    sp_mmu_slot_map(7, out_page);
    for (i = 0; i != TUNES; ++i) {
        at = (uint16_t)(uint8_t)(out_page - SAMPLES_PAGE) * 0x2000 + ((uint16_t)out - 0xE000);
        tune_at[i] = at;
        make(&recipes[i]);
        tune_length[i] = (uint16_t)(uint8_t)(out_page - SAMPLES_PAGE) * 0x2000 + ((uint16_t)out - 0xE000) - at;
        for (n = PAD; n; --n)
            put(REST);
    }
    sp_mmu_slot_map(7, old);
}

/* The ROM's beep has a period of 8 * hl + 236 T-states, the AY one of 32. */
static uint8_t beep_of(uint16_t address) __z88dk_fastcall
{
    return (uint8_t)((orig_word(address) * 8 + 236 + 16) >> 5);
}

void *sound_make(void)
{
    uint8_t slot3, timing = (ZXN_READ_REG(REG_MACHINE_TYPE) >> 4) & 7;

    period = 448;               /* T-states of two lines */
    samples_50 = 156;
    samples_60 = 131;           /* HDMI: 312 and 262 lines */
    if ((ZXN_READ_REG(REG_VIDEO_TIMING) & 7) != 7) {
        samples_60 = 132;       /* 264 lines */
        if (timing == 2 || timing == 3)
            period = 455;       /* 456, but at 50 Hz they have 311 lines */
        else if (timing == 4)
            samples_50 = samples_60 = 160;
    }
    beep_period = beep_of(0xAF40);
    lock_period = beep_of(0xA726);
    tunes_make();

    /* bit 3: the DACs. Then the first AY chip in the middle. */
    ZXN_WRITE_REG(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x08);
    ZXN_WRITE_REG(REG_PERIPHERAL_4, ZXN_READ_REG(REG_PERIPHERAL_4) | 0x20);
    IO_FFFD = 0xFF;             /* the first chip, both sides */
    ay(7, 0x3E);
    ay(1, 0);
    slot3 = ZXN_READ_MMU3();
    ZXN_WRITE_MMU3(SOUND_PAGE);
    send_make();
    ZXN_WRITE_MMU3(slot3);
    return 0;
}
