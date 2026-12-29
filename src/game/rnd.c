/* The random number of the rules in flight. rnd.h has the call. */
#include <stdint.h>

#include "game/rnd.h"

uint16_t rnd_seed = 0xF562;
uint8_t rnd_carry;

uint8_t rnd(void)
{
    uint8_t low = (uint8_t)rnd_seed, high = (uint8_t)(rnd_seed >> 8);
    uint16_t b = ((uint16_t)high << 1) + rnd_carry, h;

    h = (uint16_t)(uint8_t)b + low + (uint8_t)(b >> 8);
    rnd_carry = (uint8_t)(h >> 8);
    rnd_seed = ((h & 0xFF) << 8) | (uint8_t)b;
    return (uint8_t)h;
}
