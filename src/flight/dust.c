/* The stardust of the original has a random number of its own. Some rules
 * read its low byte (0x7063). It goes on by the stars that come back, so for
 * the rules it is one more random byte a pass. */
#include "flight/flight.h"

uint8_t dust;
uint8_t dust_turn = 0x55;
static uint16_t seed = 0x4A37;

void dust_next(void)
{
    uint8_t low = (uint8_t)seed, high = (uint8_t)(seed >> 8);
    uint8_t twice = (uint8_t)(high << 1) | (low & 1);

    seed = ((uint16_t)(uint8_t)(twice + low) << 8) | twice;
    if (!seed)
        seed = 0x4A37;
    dust = (uint8_t)seed;
}
