/* The colours of the texts: the `colour` of tile_write. Behind a character is
 * Layer 2. screen_setup loads them. */
#ifndef TINT_H
#define TINT_H

#define TINT_WHITE 0
#define TINT_LABEL 1             /* what a value is */
#define TINT_TITLE 2
#define TINT_PRICE 3             /* prices, messages */
#define TINT_GOOD 4
#define TINT_BAD 5
#define TINT_DIM 6
#define TINT_KEY 7               /* a key to press */
/* In space, on black: what is behind can be a bright planet. */
#define TINT_NAME 8
#define TINT_NEWS 9
#define TINT_COUNTS 10
#define TINT_COUNT 11

#endif
