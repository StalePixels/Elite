/* Page 24: where everything is at this moment, between two passes of the rules.
 * It is linked and called on its own, with sp_far8 and MOTION_PAGE, and leaves
 * its results in VIEW_TABLES_PAGE for the view. */
#ifndef MOTION_H
#define MOTION_H

#include <stdint.h>
#include "game/state.h"

void *motion_none(void);        /* nothing is known: a new flight, or a cut */
void *motion_flight(void);      /* once for each picture of a flight, first */
void *motion_title(void);       /* once for each picture of the title */

#define THING_SUN SLOTS         /* a ship has the number of its slot */
#define THING_PLANET (SLOTS + 1)
#define THING_FIRE (SLOTS + 2)
#define FIRES 4
#define THINGS (THING_FIRE + FIRES)

typedef struct {
    int32_t place[3];           /* x, y, z from us, 8 for 1 */
    int8_t axes[9];             /* nose, roof, side, 127 for 1 */
    uint8_t type;               /* 0: there is none */
    uint8_t age;                /* of an explosion, in steps, from 1 */
    uint8_t radius;             /* of the ship that explodes */
} thing_t;

typedef struct {
    uint8_t parts;              /* of a pass since the last picture, PASS_PARTS for 1 */
    int8_t roll, pitch;         /* our rates */
    uint8_t ahead;              /* our way in a pass */
    thing_t things[THINGS];
} moved_t;
/* As map_geometry shows it. */
#define MOVED ((moved_t *)0x2900)

#endif
