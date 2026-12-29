/* Purchases and sales. trade.h has the calls. */
#include <stdint.h>
#include <string.h>

#include "game/orig.h"
#include "game/state.h"
#include "screens/trade.h"

#define MYRIAD 10000            /* cash_low is below this */
#define SHOP_PRICES 0x9236
#define LASER_ITEMS 0xFB99      /* the item of each type of laser, from 1 */
#define ITEM_FUEL 1
#define ITEM_MISSILE 2
#define ITEM_BAY 3
#define FULL_TANK 70
#define GOOD_GEMS 15
#define MISSION_REFUGEES 0x20

uint8_t in_tonnes(uint8_t good)
{
    return good < 13 || good == 16;
}

/* --- cash ------------------------------------------------------------------*/

static uint8_t cash_take(uint16_t low)
{
    if (cmdr.cash_low >= low) {
        cmdr.cash_low -= low;
        return 1;
    }
    if (!cmdr.cash_high)
        return 0;
    --cmdr.cash_high;
    cmdr.cash_low += MYRIAD - low;
    return 1;
}

void cash_add(uint16_t high, uint16_t low)
{
    cmdr.cash_high += high;
    cmdr.cash_low += low;
    if (cmdr.cash_low >= MYRIAD) {
        cmdr.cash_low -= MYRIAD;
        ++cmdr.cash_high;
    }
}

/* --- goods -----------------------------------------------------------------*/

static uint16_t kept_high, kept_low;
static uint8_t kept_good, kept_stock, kept_hold, kept_space;

void trade_keep(uint8_t good)
{
    kept_high = cmdr.cash_high;
    kept_low = cmdr.cash_low;
    kept_good = good;
    kept_stock = cmdr.stock[good];
    kept_hold = cmdr.hold[good];
    kept_space = cmdr.space;
}

void trade_undo(void)
{
    cmdr.cash_high = kept_high;
    cmdr.cash_low = kept_low;
    cmdr.stock[kept_good] = kept_stock;
    cmdr.hold[kept_good] = kept_hold;
    cmdr.space = kept_space;
}

uint8_t trade_buy(uint8_t good, uint8_t n)
{
    uint8_t i, crime;

    if (cmdr.stock[good] < n)
        return TRADE_AMOUNT;
    cmdr.stock[good] -= n;
    for (i = n; i; --i) {
        if (!cash_take(price[good]))
            return TRADE_CASH;
    }
    if (in_tonnes(good)) {
        if (cmdr.space < n)
            return TRADE_ROOM;
        cmdr.space -= n;
    }
    if (cmdr.hold[good] > (uint8_t)(255 - n))
        return TRADE_ROOM;
    cmdr.hold[good] += n;
    if (good == 3 || good == 6)
        crime = n << 2;
    else if (good == 10)
        crime = n << 1;
    else
        return TRADE_DONE;
    if (cmdr.legal > (uint8_t)(255 - crime))
        cmdr.legal = 255;
    else
        cmdr.legal += crime;
    return TRADE_DONE;
}

uint8_t trade_sell(uint8_t good, uint8_t n)
{
    if (cmdr.hold[good] < n)
        return TRADE_AMOUNT;
    cmdr.hold[good] -= n;
    if (in_tonnes(good))
        cmdr.space += n;
    for (; n; --n)
        cash_add(0, price[good]);
    return TRADE_DONE;
}

/* --- the shop --------------------------------------------------------------*/

uint8_t shop_count(void)
{
    uint8_t n = cmdr.tech + 3;

    return n < 12 ? n : 14;
}

void shop_price(uint8_t item, uint16_t *high, uint16_t *low)
{
    uint16_t at = SHOP_PRICES + (uint16_t)(uint8_t)(item - 1) * 3;

    *high = orig_byte(at);
    *low = item == ITEM_FUEL ? fuel_price : orig_word(at + 1);
}

uint8_t laser_of(uint8_t item)
{
    if (item == 5)
        return 1;
    if (item == 6)
        return 2;
    if (item == 13)
        return 3;
    return 4;
}

uint8_t shop_buy(uint8_t item)
{
    uint16_t high, low;
    uint8_t *has = &cmdr.nova + item;

    shop_price(item, &high, &low);
    if (cmdr.cash_high < high)
        return SHOP_CASH;
    cmdr.cash_high -= high;
    if (!cash_take(low)) {
        cmdr.cash_high += high;
        return SHOP_CASH;
    }
    if (item == ITEM_FUEL) {
        if (cmdr.nova)
            return SHOP_NONE;
        fuel_price = 0;
        cmdr.fuel = FULL_TANK;
        return SHOP_FUEL;
    }
    if (item == ITEM_MISSILE) {
        if (cmdr.missiles >= 4)
            return SHOP_FULL;
        ++cmdr.missiles;
        return SHOP_DONE;
    }
    if (item == 5 || item == 6 || item >= 13)
        return SHOP_LASER;
    if (*has)
        return SHOP_HAS;
    if (item == ITEM_BAY)
        cmdr.space += 15;
    *has = 0xFF;
    return SHOP_DONE;
}

void laser_fit(uint8_t mount, uint8_t type)
{
    uint8_t old = cmdr.laser[mount];
    uint16_t high, low;

    cmdr.laser[mount] = type;
    if (!old)
        return;
    shop_price(orig_byte(LASER_ITEMS + old), &high, &low);
    cash_add(high, low);
}

/* --- the first mission -----------------------------------------------------*/

void refugees_take(void)
{
    cmdr.bay = 'Y';
    cmdr.space = 0;
    memset(cmdr.hold, 0, GOODS);
    cmdr.missions |= MISSION_REFUGEES;
}

uint8_t refugees_land(void)
{
    if (cmdr.nova || !(cmdr.missions & MISSION_REFUGEES))
        return 0;
    cmdr.missions ^= MISSION_REFUGEES;
    ++cmdr.kills[2];
    cmdr.hold[GOOD_GEMS] = 100;
    cmdr.space = 35;
    return 1;
}
