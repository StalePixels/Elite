/* What trade does to the state. Nothing here draws. */
#ifndef TRADE_H
#define TRADE_H

#include <stdint.h>

#define GOODS 17

/* Results: 0, or the short text that says why not, as a code. */
#define TRADE_DONE 0
#define TRADE_AMOUNT 0xB0       /* more than there is */
#define TRADE_CASH 0xC5
#define TRADE_ROOM 0xCE

uint8_t in_tonnes(uint8_t good);

/* Cash, stock, one good of the hold and the room as they are now, and back to
 * that. The legal status does not come back. */
void trade_keep(uint8_t good);
void trade_undo(void);

uint8_t trade_buy(uint8_t good, uint8_t n);     /* 0xB3A1, after trade_keep */
uint8_t trade_sell(uint8_t good, uint8_t n);    /* 0xB501 */
void cash_add(uint16_t high, uint16_t low);     /* 0xB84D, 0xB861 */

/* The shop. Items from 1 to 14. */
#define SHOP_DONE 0             /* paid and fitted */
#define SHOP_CASH 1             /* nothing paid */
#define SHOP_HAS 2              /* there is one; paid */
#define SHOP_FULL 3             /* 4 missiles; paid */
#define SHOP_LASER 4            /* paid: laser_fit comes next */
#define SHOP_NONE 5             /* no fuel here; paid */
#define SHOP_FUEL 6             /* the tank is full */

uint8_t shop_count(void);       /* how many items this system has */
void shop_price(uint8_t item, uint16_t *high, uint16_t *low);
uint8_t shop_buy(uint8_t item);
uint8_t laser_of(uint8_t item); /* the type of laser of an item */
void laser_fit(uint8_t mount, uint8_t type);    /* with the money for the old one */

void refugees_take(void);       /* mission 1 */
uint8_t refugees_land(void);    /* 1: they were on board */

#endif
