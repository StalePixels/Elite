/* The screens of the station that change the state: buy, sell and equip. They
 * keep the program until the player leaves them. */
#include <stdint.h>

#include "game/parts.h"
#include "game/state.h"
#include "screens/tint.h"
#include "screens/keys.h"
#include "screens/say.h"
#include "screens/screens.h"
#include "screens/text.h"
#include "screens/draw.h"
#include "screens/trade.h"

#define NOTE_STEPS 36           /* 0xB0AF, how long a note shows */

/* Results of amount_ask. */
#define ANSWER_YES 0            /* the deal is made */
#define ANSWER_AGAIN 1          /* refused, and the note has shown */
#define ANSWER_SKIP 2
#define ANSWER_LEAVE 3

static uint8_t amount;
static uint8_t good;            /* 0 to 16 */

static void note_end(void)
{
    sound_beep();
    steps_wait(NOTE_STEPS);
}

/* The cash after a deal (0xB395). */
static void note_cash(void)
{
    at_col(3);
    say_code(CODE_CASH);
    note_end();
}

/* Why a deal is not made (0xB3E8). */
static void note_refusal(uint8_t c)
{
    at_col(3);
    text_ink = TINT_BAD;
    say_code(c);
    say_code('?');
    text_ink = TINT_WHITE;
    trade_undo();
    note_end();
}

typedef uint8_t (*deal_t)(uint8_t good, uint8_t n);

static uint8_t deal_try(deal_t deal)
{
    uint8_t r;

    if (!deal)
        return 1;
    trade_keep(good);
    r = deal(good, amount);
    if (!r)
        return 1;
    note_refusal(r);
    return 0;
}

/* A number of one or two digits (0xB333). The deal is made after the first
 * digit already. A second one undoes it and makes the deal with both, and a key
 * that is no digit leaves it made and ends the screen: so does the original. */
static uint8_t amount_ask(deal_t deal)
{
    uint8_t c, r = ANSWER_LEAVE;

    text_caret = 1;
again:
    amount = 0;
    do {
        c = key_wait();
        if (c == KEY_ENTER) {
            r = ANSWER_SKIP;
            goto end;
        }
    } while (c < '1' || c == KEY_DELETE);
    if (c > '9')
        goto end;
    amount = c - '0';
    say_code(c);
    if (!deal_try(deal)) {
        r = ANSWER_AGAIN;
        goto end;
    }
    do {
        c = key_wait();
        if (c == KEY_ENTER) {
            r = ANSWER_YES;
            goto end;
        }
        if (c == KEY_DELETE) {
            text_back();
            trade_undo();
            goto again;
        }
    } while (c < '0');
    if (c > '9')
        goto end;
    amount = amount * 10 + c - '0';
    say_code(c);
    trade_undo();
    r = deal_try(deal) ? ANSWER_YES : ANSWER_AGAIN;
end:
    text_caret = 0;
    return r;
}

/* Asks how many (0xB444). */
static void amount_prompt(void)
{
    prompt_open();
    text_ink = TINT_LABEL;
    text_start = 1;
    say_code(SHORT(0x2C));
    good_name(good);
    say_code('/');
    good_unit(good);
    say_code(' ');
    text_ink = TINT_WHITE;
    say_line('?');
}

/* Asks for one good until there is an answer. Returns 0 when the player leaves
 * the screen. The place is then again where the list goes on. */
static uint8_t good_deal(deal_t deal)
{
    uint8_t x = text_x, y = text_y, r;

    do {
        amount_prompt();
        r = amount_ask(deal);
    } while (r == ANSWER_AGAIN);
    if (r == ANSWER_LEAVE)
        return 0;
    if (r == ANSWER_YES)
        note_cash();
    text_x = x;
    text_y = y;
    return 1;
}

static void leave(uint8_t n)
{
    view = n;
    if (n == SCREEN_STOCK)
        screen_stock();
    else
        screen_status();
}

/* --- cargo -----------------------------------------------------------------*/

void screen_buy(void)
{
    if (cmdr.nova || cmdr.missions & 0x20) {
        if (!(cmdr.missions & 0x20)) {
            ground(BACK_NOVA);
            say_long(92);
            text_x = 1;
            text_y = 2;
            say_long(91);
            if (key_wait() == 'Y')
                refugees_take();
        }
        steps_wait(NOTE_STEPS);
        leave(SCREEN_STOCK);
        return;
    }
    ground(BACK_BUY);
    text_x = 16;
    goods_heads();
    for (good = 0; good < GOODS; ++good) {
        if (good_offer(good) && !good_deal(trade_buy))
            break;
    }
    leave(SCREEN_STOCK);
}

void screen_sell(void)
{
    if (refugees_land()) {
        ground(BACK_BLUE);
        say_long(92);
        text_x = 0;
        text_y = 7;
        say_long(15);
        sound_beep();
        key_wait();
        steps_wait(NOTE_STEPS);
        leave(SCREEN_STOCK);
        return;
    }
    ground(BACK_STOCK);
    say_long(150);
    text_ink = TINT_TITLE;
    say_code(SHORT(0x2D));
    text_caps = CAPS_ALL;
    say_code(SHORT(0x2E));
    text_caps = CAPS_MIXED;
    text_ink = TINT_WHITE;
    say_code(0x77);
    for (good = 0; good < GOODS; ++good) {
        if (!good_hold(good))
            continue;
        if (!good_deal(trade_sell)) {
            leave(SCREEN_STOCK);
            return;
        }
        draw_line();
    }
    steps_wait(40);
    leave(SCREEN_STOCK);
}

/* --- the shop --------------------------------------------------------------*/

static void shop_list(uint8_t count)
{
    uint8_t n, priced = 0;
    uint16_t high, low;

    ground(BACK_SHOP);
    say_long(150);
    text_ink = TINT_TITLE;
    text_caps = CAPS_ALL;
    say_code(SHORT(0x2F));
    say_code(' ');
    say_code(SHORT(0x19));
    text_caps = CAPS_MIXED;
    draw_line();
    draw_line();
    for (n = 1; n <= count; ++n) {
        if (n == 1 && cmdr.nova)
            continue;
        text_ink = TINT_KEY;
        say_number(n, 3, 0);
        at_col(4);
        text_ink = TINT_WHITE;
        say_code(0x68 + n);
        at_col(22);
        text_ink = TINT_PRICE;
        /* A fault of the original: with no fuel for sale, each item shows the
         * price of the one before it. The player pays the right one. */
        shop_price(++priced, &high, &low);
        say_money(high, low);
        draw_line();
    }
    text_ink = TINT_WHITE;
}

/* The mount of a new laser (0xB65A). Returns 0 with a key that is none. */
static uint8_t laser_mount(uint8_t item)
{
    uint8_t type = laser_of(item), n;

    ground(BACK_PLAIN);
    at_col(4 + type);
    at_row(14);
    text_ink = TINT_TITLE;
    say_code(0x68 + item);
    text_ink = TINT_WHITE;
    at_row(16);
    for (n = 0; n < 4; ++n) {
        at_col(10);
        text_ink = TINT_KEY;
        say_code('0' + n);
        say_code(' ');
        text_ink = TINT_WHITE;
        say_line(0x60 + n);
    }
    prompt_open();
    text_ink = TINT_LABEL;
    say_code(SHORT(0x0F));
    say_code('?');
    text_ink = TINT_WHITE;
    text_caret = 1;
    n = key_wait();
    text_caret = 0;
    if (n < '0' || n > '3')
        return 0;
    say_line(n);
    laser_fit(n - '0', type);
    return 1;
}

void screen_equip(void)
{
    uint8_t count = shop_count(), r;

    shop_list(count);
    for (;;) {
        prompt_open();
        text_ink = TINT_LABEL;
        say_code(0x7F);
        say_code('?');
        say_code(' ');
        text_ink = TINT_WHITE;
        trade_keep(0);
        if (amount_ask(0) != ANSWER_YES)
            break;
        draw_line();
        if (amount > count)
            break;
        r = shop_buy(amount);
        if (r == SHOP_CASH) {
            note_refusal(TRADE_CASH);
            continue;
        }
        if (r == SHOP_NONE)
            continue;
        if (r == SHOP_HAS || r == SHOP_FULL) {
            text_ink = TINT_BAD;
            say_code(r == SHOP_FULL ? 0x7C : 0x68 + amount);
            say_code(' ');
            say_code(0x1E);
            text_ink = TINT_WHITE;
            note_end();
            trade_undo();
            break;
        }
        if (r == SHOP_LASER && !laser_mount(amount)) {
            trade_undo();
            break;
        }
        note_cash();
        if (r != SHOP_DONE)
            shop_list(count);
    }
    leave(SCREEN_STATUS);
}
