/* The printer for the other banks: say() is in main memory and calls the bank
 * of the screens. A place is in the original's 32x24 characters. */
#ifndef SAY_H
#define SAY_H

#include <stdint.h>

#define SAY_LONG 0              /* text a of the long ones */
#define SAY_CODE 1              /* a character or a short text, as a code of a short text */
#define SAY_AT 2                /* the next character goes to column a + 1, row b */
#define SAY_INK 3               /* TINT_ a */
#define SAY_NUMBER 4            /* b, with zeros up to a digits */
#define SAY_BACK 5              /* a new empty screen with the ground BACK_ a */
#define SAY_ERASE 6             /* row a is empty, and the place is its start */
#define SAY_NAME 7              /* asks with text a, takes up to b characters: typed_name */
#define SAY_KEY 8               /* waits for a key, and returns it */
#define SAY_WAIT 9              /* a steps of 1/50 s */
#define SAY_COLOUR 10           /* TINT_ a for b characters from the place on */
#define SAY_WIPE 12             /* no text, small letters, the place is the top */
#define SAY_KEYS_OFF 11         /* forgets all keys, and waits until none is down */

#define BACK_PLAIN 0            /* header bar and a dark ground */
#define BACK_TABLE 1            /* with a box for the heads and bands from row 6 */
#define BACK_STOCK 2            /* bands from row 4 */
#define BACK_SHOP 3             /* bands from row 3 */
#define BACK_RED 4
#define BACK_BLUE 5
#define BACK_VIOLET 6
#define BACK_CHART 7            /* black under the bar */
#define BACK_BLUE_BAR 9         /* the menu of files */
#define BACK_BUY 10             /* the same, under a bar with two rows */
#define BACK_NOVA 11
#define BACK_WORLD 8            /* with the planet of `chosen` */

uint8_t say(uint8_t what, uint8_t a, uint16_t b);

extern char typed_name[11];

/* In the bank. */
void *say_run(void);
extern uint8_t say_what, say_a, say_result;
extern uint16_t say_b;

#endif
