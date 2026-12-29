/* The original's random number (0xED24): one word and the carry before it.
 * Main memory. */
#ifndef RND_H
#define RND_H

#include <stdint.h>

extern uint16_t rnd_seed;
extern uint8_t rnd_carry;       /* 0 or 1 */

uint8_t rnd(void);

#endif
