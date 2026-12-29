/* The printer, 0xB760 to 0xBE00 of the original. All texts come from the
 * player's file, by number. docs/map.md has their codes. */
#ifndef TEXT_H
#define TEXT_H

#include <stdint.h>

/* The place of the last character, in the original's 32x24: the next one goes
 * to column text_x + 1. */
extern uint8_t text_x, text_y;
extern uint8_t text_ink;        /* TINT_ */
extern uint8_t text_caps;       /* CAPS_ */
extern uint8_t text_start;      /* 1: the next letter starts a word */
extern uint8_t text_one;        /* 1: the next letter is a capital, once */

#define CAPS_MIXED 0
#define CAPS_ALL 1
#define CAPS_NONE 2

/* Short texts and controls, as codes for say_code. */
#define SHORT(n) ((uint8_t)((n) + 0xA0))        /* for 0x00 to 0x5F */
#define CODE_HERE 2
#define CODE_CHOSEN 3
#define CODE_COMMANDER 4
#define CODE_FUEL 5
#define CODE_CAPS 6
#define CODE_CASH 7
#define CODE_MIXED 8

void text_setup(void);          /* once: where each text starts */
void text_random(void);         /* the random words of `chosen` from here on */

void say_code(uint8_t c);       /* 0xBA9D: a code of a short text */
void say_long(uint8_t n);       /* 0xBAD7: long text n, 1 to 255 */
void say_codes(const char *s);  /* codes, to a 0 */
void say_line(uint8_t c);       /* a code, then a new line */
void say_ink(uint8_t c, uint8_t ink);   /* a code in another colour */
void say_label(uint8_t c);      /* a code and a colon, as a label */
void say_long_label(uint8_t n);
/* A number with at least `width` characters, filled up with spaces. With
 * `point`, the last digit is a tenth. */
void say_number(uint16_t v, uint8_t width, uint8_t point);
void say_zeros(uint16_t v, uint8_t width);      /* filled up with zeros */
void say_money(uint16_t high, uint16_t low);    /* 0xB7AF */
void draw_line(void);                /* 0xAFFA */
void line_part(void);           /* 0xB002: down, in the same column */
void at_row(uint8_t row);
void at_col(uint8_t col);       /* 32 and up is a new line */
void text_blank(uint8_t row);   /* an empty row */
void text_wipe(void);           /* all empty, the place is the top */
void text_back(void);           /* takes the last character away */

#endif
