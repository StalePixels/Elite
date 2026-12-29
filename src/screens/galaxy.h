/* The galaxy, 0xAC56 to 0xAF0B. docs/map.md has the rules. */
#ifndef GALAXY_H
#define GALAXY_H

#include <stdint.h>

/* The 256 systems one after the other: seeds_first, then seeds_next. */
extern uint16_t seeds[3];
#define SEEDS_X ((uint8_t)(seeds[1] >> 8))
#define SEEDS_Y ((uint8_t)(seeds[0] >> 8))
void seeds_first(void);
void seeds_next(void);

/* The name of a system, up to 8 characters and a 0. */
void seeds_name(const void *seed, char *to);

/* The system called `name` becomes `chosen`. Returns 0 when there is none, and
 * `chosen` stays what it was. */
uint8_t galaxy_search(const char *name);

/* economy, government, tech, population and productivity of `s` from its seeds. */
void system_data(void);

#endif
