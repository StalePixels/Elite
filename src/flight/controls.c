/* Keyboard and joystick, 50 times a second in the interrupt: which keys are
 * down, and the rates of roll, pitch and speed. Main memory, and nothing below
 * 0x8000 or in a bank.
 *
 * keys[] collects bits until the rules or the screens take them. The bits come
 * from the original's table, which controls_setup copies.
 */
#include <stdint.h>
#ifdef __SDCC
#include <z80.h>
#define port_read(p) z80_inp(p)
#else
uint8_t port_read(uint16_t port);
#endif

#include "game/state.h"
#include "game/orig.h"
#include "flight/flight.h"

#define KEYS 40
#define STICK 7                 /* place of the keys 5 to 9: a joystick can send them */

static uint8_t key_code[KEYS], key_place[KEYS], key_bit[KEYS];

void controls_setup(void)
{
    uint8_t i;

    for (i = 0; i < KEYS; ++i) {
        key_code[i] = orig_byte(0xFB51 + i);
        key_place[i] = orig_byte(0xFF58 + (i << 1));
        key_bit[i] = orig_byte(0xFF59 + (i << 1));
    }
    options = orig_byte(0xFC14);
}

#define ROLL_STEP 0x00FF
#define ROLL_REST 0x003C
#define PITCH_STEP 0x0066
#define PITCH_REST 0x0024
#define SPEED_STEP 0x00A0

/* The new rate. way: bit 0 to the negative side, bit 1 to the other. */
static uint16_t turn(uint16_t rate, uint8_t way, uint16_t step, uint16_t rest)
{
    uint8_t negative;

    way &= 3;
    if (way == 3)
        return rate;
    if (!way) {
        if (!(options & OPTION_DAMP))
            return rate;
        step = rest;
    } else {
        negative = way & 1;
        if (!(rate & 0x7FFF))
            return negative ? step | 0x8000 : step;
        if (negative == (uint8_t)(rate >> 15)) {
            rate += step;
            return rate & 0x1000 ? rate - step : rate;
        }
        if (options & OPTION_STOP)
            return 0;
    }
    rate -= step;
    return rate & 0x4000 ? 0 : rate;
}

/* The keys 5 to 9 as left, right, down and up of two kinds of joystick. */
static uint8_t stick_way(uint8_t b, uint8_t kind)
{
    if (kind == 2)
        return b >> 1;
    return (b & 0x01 ? 8 : 0) | (b & 0x04) | (b & 0x10 ? 2 : 0) | (b & 0x08 ? 1 : 0);
}

void controls_frame(void)
{
    uint8_t row, line = 0xFE, down, i, stick = 0, way, kind, swap;

    key_char = 0xFF;
    for (row = 7; ; --row) {
        down = ~port_read(((uint16_t)line << 8) | 0xFE) & 0x1F;
        for (i = row; down; down >>= 1, i += 8)
            if (down & 1) {
                key_char = key_code[i];
                if (key_place[i] == STICK)
                    stick |= key_bit[i];
                else
                    keys[key_place[i]] |= key_bit[i];
            }
        if (!row)
            break;
        line = (line << 1) | 1;
    }

    way = keys[1] & 0x0F;
    kind = options & OPTION_STICK;
    swap = options;
    if (kind == 1) {
        way = port_read(0xFF1F);
        if (way & 0x10)
            keys[3] |= 1;
        way &= 0x0F;
        swap ^= OPTION_SWAP_PITCH | OPTION_SWAP_ALL;
    } else if (kind) {
        way = stick_way(stick, kind);
        if (keys[0] & 0x40)
            keys[3] |= 1;
    }
    if (swap & OPTION_SWAP_ALL)
        way = ((way & 5) << 1) | ((way & 10) >> 1);
    if (swap & OPTION_SWAP_PITCH)
        way = (way & 3) | ((way & 4) << 1) | ((way & 8) >> 1);

    if (!kind && keys[1]) {
        /* The keys of flight are close to these, which must not work with them. */
        keys[2] &= 0x7F;
        keys[3] &= 0x7B;
    }
    keys[1] = (keys[1] & 0xF0) | way;
    if (keys[0] & 0x40) {
        keys[0] &= ~0x40;
        if (keys[2] & 0x80)
            key_char = 0xFE;
    }

    if (view > VIEW_RIGHT)
        return;
    way = keys[1];
    keys[1] = 0;
    rate_roll = turn(rate_roll, way, ROLL_STEP, ROLL_REST);
    rate_pitch = turn(rate_pitch, way >> 2, PITCH_STEP, PITCH_REST);
    way &= 0x30;
    if (way == 0x20) {
        if (rate_speed < SPEED_STEP)
            rate_speed = 0;
        else
            rate_speed -= SPEED_STEP;
    } else if (way == 0x10) {
        rate_speed += SPEED_STEP;
        if (rate_speed & 0x2000)
            rate_speed -= SPEED_STEP;
    }
}
