/* Inside the screens. */
#ifndef SCREENS_H
#define SCREENS_H

#include <stdint.h>

/* The numbers of the screens, in `view`. */
#define SCREEN_BUY 4
#define SCREEN_SELL 5
#define SCREEN_EQUIP 6
#define SCREEN_CHART 7
#define SCREEN_NEAR 8
#define SCREEN_DATA 9
#define SCREEN_PRICES 10
#define SCREEN_STATUS 11
#define SCREEN_STOCK 12

#define PROMPT_ROW 21
#define GOODS_ROWS 17

/* Patterns of our own, after the last character of the font. */
#define TILE_CARET 0x7C

/* The cursor of the charts: a sprite, two 4-bit patterns of it, and the group
 * of 16 colours of the first sprite palette. The panel uses other ones. */
#define CURSOR_SPRITE 127
#define CURSOR_PATTERN 120
#define CURSOR_SLICE 15

extern uint8_t text_caret;      /* 1: key_wait shows where the text goes on */

/* Draws a ground, shows it, and leaves an empty text screen: the place is the
 * top, letters are mixed, the colour is white. */
void ground(uint8_t style);
void ground_show(void);         /* the second half, after back_draw and more */
void condition(void);           /* 0xA511: the sign for the danger, in flight */

/* deals.c */
void screen_buy(void);
void screen_sell(void);
void screen_equip(void);
/* pages.c */
void screen_data(void);
void screen_prices(void);
void screen_status(void);
void screen_stock(void);
void goods_heads(void);         /* the heads of the columns */
void good_name(uint8_t n);
void good_unit(uint8_t n);
uint8_t good_offer(uint8_t n);  /* 0xAF63: a row. 0: none for sale */
uint8_t good_hold(uint8_t n);   /* 0xAFB9: a row without its end. 0: none, no row */
void distance_say(void);        /* 0xAE5A */
/* charts.c */
void screen_chart(void);
void screen_near(void);
void chart_step(void);
void chart_leave(void);         /* no cursor */

#endif
