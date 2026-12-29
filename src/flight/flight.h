/* What the flight bank gives to the loop and the other parts, besides
 * game/parts.h and game/state.h. All variables are in main memory.
 *
 * A pass in flight, from the loop:
 *
 *     if (FLIGHT_FIND)
 *         galaxy_find();
 *     flight_pass();
 *     if (asks & ASK_JUMP) {
 *         flight_jump();
 *         if (asks & ASK_FIND)
 *             galaxy_find();
 *         flight_arrive();
 *         if (!witch)
 *             galaxy_market();
 *     }
 */
#ifndef FLIGHT_H
#define FLIGHT_H

#include <stdint.h>

#include "game/state.h"

/* The H key asks for a jump in this pass, so `chosen` must be the system at
 * the cursor before the pass. */
#define FLIGHT_FIND ((keys[2] & 0x30) == 0x10 && !countdown && danger)

/* More bits of asks */
#define ASK_FIND 0x20           /* after flight_jump: a new galaxy */
#define ASK_BEEP 0x40           /* the short sound of a message */
#define ASK_OVER 0x80           /* the scene of the death is over: the title */

void *flight_arrive(void);      /* 0xD68B or 0xD6B3, and the rest of the pass */
/* After flight_dock: the station does not want us, and the game is over with
 * text 0x0D. The missions come first: cmdr.mission 1 or 2 is an offer, 5 is won,
 * and 4 ends the game with text 0xD4. */
extern uint8_t dock_refused;

extern uint8_t cloak;           /* 0xA80C, our cloaking device is on */
extern uint8_t nova_on, nova_radius;    /* 0xA87C, 0x74BD: the sun grows */
extern uint8_t danger_light;    /* the danger that the panel shows, 0xA4BD */
extern uint8_t flash;           /* a colour that lights the view, 0: none.
                                 * Who shows it clears it */

/* The byte of the stardust that some rules use as a random number, 0x7063,
 * and the turn of 0x9A09. dust.c. */
extern uint8_t dust;
extern uint8_t dust_turn;
void dust_next(void);

/* controls.c, main memory. Once, when the original's code is loaded: the keys,
 * and the first options. */
void controls_setup(void);

#endif
