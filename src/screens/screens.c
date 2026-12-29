/* The entries of the bank, and what all screens share. */
#include <stdint.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "game/orig.h"
#include "game/parts.h"
#include "game/state.h"
#include "screens/draw.h"
#include "screens/tint.h"
#include "screens/keys.h"
#include "screens/say.h"
#include "screens/screens.h"
#include "screens/text.h"
#include "screens/tiles.h"

#define FONT 0xC000             /* where it is on the tape */
#define FONT_BYTES 0x2D8
#define PATTERNS 0x6000         /* page 11 */
#define CLEAR 0xE3

#define RGB(r, g, b) (uint8_t)((r) * 32u + (g) * 4u + (b) / 2u), (b) & 1

/* For each TINT_ what is behind, which is clear, and the colour. */
static const uint8_t inks[TINT_COUNT * 4] = {
    CLEAR, 0, RGB(7, 7, 7),
    CLEAR, 0, RGB(2, 6, 7),
    CLEAR, 0, RGB(7, 7, 5),
    CLEAR, 0, RGB(7, 6, 2),
    CLEAR, 0, RGB(2, 7, 3),
    CLEAR, 0, RGB(7, 3, 2),
    CLEAR, 0, RGB(3, 4, 5),
    CLEAR, 0, RGB(7, 7, 0),
    RGB(0, 0, 0), RGB(3, 7, 7),
    RGB(0, 0, 0), RGB(7, 6, 2),
    RGB(0, 0, 0), RGB(7, 7, 5),
};

/* 16 colours of the sprites for the cursor. Pixel 3 is clear. */
static const uint8_t cursor_colours[] = {
    RGB(0, 0, 0), RGB(7, 7, 7), RGB(7, 5, 0), CLEAR, 0,
};

static const uint8_t caret_pattern[8] = { 0, 0x7E, 0x7E, 0x7E, 0x7E, 0x7E, 0x7E, 0 };

/* The quarter of a cursor from its middle to the right and down: 8 rows of 8
 * pixels, '.' for a clear one. The other three are its mirror images. */
static const char cursor_quarters[2][65] = {
    "....2211"
    "....0000"
    "........"
    "........"
    "20......"
    "20......"
    "10......"
    "10......",
    ".......1"
    ".......2"
    "......12"
    ".....120"
    "....12.."
    "..112..."
    "112.0..."
    "........",
};

static void cursor_make(uint8_t pattern, const char *quarter)
{
    uint8_t y, x, c, both = 0;

    IO_SPRITE_SLOT = pattern >> 1 | (pattern & 1) << 7;
    for (y = 0; y < 16; ++y) {
        for (x = 0; x < 16; ++x) {
            c = quarter[(y < 8 ? 7 - y : y - 8) * 8 + (x < 8 ? 7 - x : x - 8)];
            both = both << 4 | (c == '.' ? 3 : c - '0');
            if (x & 1)
                IO_SPRITE_PATTERN = both;
        }
    }
}

/* n colours of 2 bytes into a palette, an RPC_SELECT_ value. */
static void colours_load(uint8_t select, uint8_t first, const uint8_t *from, uint8_t n)
{
    uint8_t old = ZXN_READ_REG(REG_PALETTE_CONTROL);

    ZXN_NEXTREGA(REG_PALETTE_CONTROL, (old & 0x0F) | select);
    ZXN_NEXTREGA(REG_PALETTE_INDEX, first);
    for (n <<= 1; n; --n) {
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *from);
        ++from;
    }
    ZXN_NEXTREGA(REG_PALETTE_CONTROL, old);
}

void *screen_setup(void)
{
    uint8_t n;

    sp_mmu_slot_map(2, 10);
    sp_mmu_slot_map(3, 11);
    orig_copy((void *)(PATTERNS + ' ' * 8), FONT, FONT_BYTES);
    for (n = 0; n < 8; ++n)
        ((uint8_t *)PATTERNS)[TILE_CARET * 8 + n] = caret_pattern[n];
    text_setup();
    text_wipe();
    tile_fill(0, 0, 40, 32, ' ', TINT_WHITE);
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, CLEAR);
    colours_load(RPC_SELECT_TILEMAP_PALETTE_0, 0, inks, TINT_COUNT * 2);
    colours_load(RPC_SELECT_SPRITES_PALETTE_0, CURSOR_SLICE * 16, cursor_colours, 4);
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 0x08);
    ZXN_NEXTREG(REG_CLIP_WINDOW_TILEMAP, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_TILEMAP, 159);
    ZXN_NEXTREG(REG_CLIP_WINDOW_TILEMAP, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_TILEMAP, 255);
    ZXN_NEXTREG(REG_TILEMAP_BASE_ADDRESS, 0x00);
    ZXN_NEXTREG(REG_TILE_DEFINITIONS_BASE_ADDRESS, 0x20);
    /* On, in text mode. */
    ZXN_NEXTREG(REG_TILEMAP_CONTROL, 0x88);
    for (n = 0; n < 2; ++n)
        cursor_make(CURSOR_PATTERN + n, cursor_quarters[n]);
    chart_leave();
    return 0;
}

/* --- what screens share ----------------------------------------------------*/

void ground_show(void)
{
    chart_leave();
    flip();
    frame_wait();
    text_wipe();
    text_ink = TINT_WHITE;
    text_caps = CAPS_MIXED;
}

void ground(uint8_t style)
{
    back_draw(style);
    ground_show();
}

/* The original's two characters, in the colour of the danger. */
void condition(void)
{
    static uint8_t blink;
    uint8_t ink = TINT_BAD, c = 0x21;

    if (danger == DANGER_DOCKED)
        return;
    if (danger == DANGER_FLASH) {
        if (++blink & 16)
            ink = TINT_DIM;
    } else if (danger != DANGER_RED) {
        ink = danger == DANGER_GREEN ? TINT_GOOD : TINT_KEY;
        c = 0x23;
    }
    tile_write(TILE_COL + 28, TILE_ROW + 1, c, ink);
    tile_write(TILE_COL + 29, TILE_ROW + 1, c + 1, ink);
}

/* --- the entries -----------------------------------------------------------*/

static uint8_t shown_view, shown_message, shown_name, shown_count;
static uint16_t shown_number;
#define NOTHING 0xFF

static void shown_reset(void)
{
    shown_view = shown_message = shown_count = NOTHING;
}

void *screen_clear(void)
{
    chart_leave();
    text_wipe();
    text_ink = TINT_WHITE;
    text_caps = CAPS_MIXED;
    shown_reset();
    return 0;
}

void *screen_open(void)
{
    chart_leave();
    shown_reset();
    switch (view) {
    case SCREEN_BUY:
        screen_buy();
        break;
    case SCREEN_SELL:
        screen_sell();
        break;
    case SCREEN_EQUIP:
        screen_equip();
        break;
    case SCREEN_CHART:
        screen_chart();
        break;
    case SCREEN_NEAR:
        screen_near();
        break;
    case SCREEN_DATA:
        screen_data();
        break;
    case SCREEN_PRICES:
        screen_prices();
        break;
    case SCREEN_STATUS:
        screen_status();
        break;
    case SCREEN_STOCK:
        screen_stock();
        break;
    }
    return 0;
}

/* The countdown at the top left. It counts passes and shows half of them. */
static void countdown_say(void)
{
    uint8_t n = countdown ? (countdown + 1) >> 1 : 0;

    if (n == shown_count)
        return;
    shown_count = n;
    tile_fill(TILE_COL + 2, TILE_ROW + 1, 2, 1, ' ', TINT_WHITE);
    if (!n)
        return;
    text_y = 1;
    text_x = 1;
    text_ink = view > VIEW_RIGHT ? TINT_KEY : TINT_COUNTS;
    say_number(n, 2, 0);
    text_ink = TINT_WHITE;
}

void *screen_step(void)
{
    condition();
    if (danger != DANGER_DOCKED)
        countdown_say();
    if (view == SCREEN_CHART || view == SCREEN_NEAR)
        chart_step();
    return 0;
}

/* --- in flight -------------------------------------------------------------*/

#define MESSAGE_ROW 14
#define MESSAGE_LAST 3          /* it goes away for the last steps of its time */
#define MESSAGE_GONE SHORT(0x5D)        /* a name comes before it */
#define MESSAGE_BOUNTY SHORT(0x42)      /* a number comes before it */
#define NAME_ALONE 0x73         /* a name so long that it starts further left */

void *screen_flight_text(void)
{
    text_caps = CAPS_MIXED;
    if (view != shown_view) {
        shown_view = view;
        tile_fill(TILE_COL + 10, TILE_ROW + 1, 20, 1, ' ', TINT_WHITE);
        text_y = 1;
        text_x = 10;
        text_start = 1;
        text_ink = TINT_NAME;
        say_code(0x60 + view);
        say_code(SHORT(0x0F));
        text_ink = TINT_WHITE;
    }
    countdown_say();
    if (message_time < MESSAGE_LAST) {
        if (shown_message != NOTHING) {
            text_blank(MESSAGE_ROW);
            shown_message = NOTHING;
        }
        return 0;
    }
    if (message_text == shown_message && message_name == shown_name &&
        message_number == shown_number)
        return 0;
    shown_message = message_text;
    shown_name = message_name;
    shown_number = message_number;
    text_blank(MESSAGE_ROW);
    text_y = MESSAGE_ROW;
    text_x = message_col;
    text_start = 1;
    text_ink = TINT_NEWS;
    if (message_text == MESSAGE_GONE) {
        if (message_name != NAME_ALONE)
            text_x += 3;
        say_code(message_name);
    } else if (message_text == MESSAGE_BOUNTY)
        say_number(message_number, 0, 1);
    say_code(message_text);
    text_ink = TINT_WHITE;
    return 0;
}

void *screen_text(void)
{
    text_x = text_col;
    text_y = text_row;
    text_start = 1;
    text_ink = TINT_NEWS;       /* it can be over a planet */
    say_long(text_number);
    text_ink = TINT_WHITE;
    return 0;
}

/* --- missions, and messages that fill the screen ---------------------------*/

static void notice(uint8_t style, uint8_t col, uint8_t row, uint8_t text)
{
    ground(style);
    say_long(92);
    text_x = col;
    text_y = row;
    say_long(text);
}

static void notice_end(void)
{
    sound_beep();
    key_wait();
    text_wipe();
    steps_wait(36);
    keys_off();
}

void *screen_offer(void)
{
    notice(BACK_VIOLET, 5, 4, 223);
    if (key_wait() != 'Y') {
        cmdr.mission = 0;
        return 0;
    }
    cmdr.missions |= 0x80;
    cmdr.mission = 3;
    notice(BACK_RED, 0, 2, 224);
    notice_end();
    return 0;
}

void *screen_won(void)
{
    ++cmdr.kills[2];
    cmdr.mission = 0;
    cmdr.missions |= 0x08;
    notice(BACK_BLUE, 0, 5, 10);
    notice_end();
    return 0;
}

void *screen_end(void)
{
    notice(BACK_RED, 3, 7, 11);
    say_long(text_number);
    say_long(93);
    text_x = 4;
    text_y = 11;
    say_long(255);
    notice_end();
    return 0;
}

void *screen_docked_jump(void)
{
    ground(BACK_PLAIN);
    text_x = 11;
    text_y = 7;
    text_caps = CAPS_ALL;
    say_long(205);
    text_caps = CAPS_MIXED;
    sound_beep();
    steps_wait(36);
    keys_off();
    return 0;
}

/* --- for the other banks ---------------------------------------------------*/

void *say_run(void)
{
    uint8_t a = say_a;

    say_result = 0;
    switch (say_what) {
    case SAY_LONG:
        say_long(a);
        break;
    case SAY_CODE:
        say_code(a);
        break;
    case SAY_AT:
        text_x = a;
        text_y = (uint8_t)say_b;
        text_start = 1;
        break;
    case SAY_INK:
        text_ink = a;
        break;
    case SAY_NUMBER:
        say_zeros(say_b, a);
        break;
    case SAY_BACK:
        ground(a);
        break;
    case SAY_ERASE:
        text_blank(a);
        text_x = 0;
        text_y = a;
        text_start = 1;
        text_caps = CAPS_MIXED;
        break;
    case SAY_NAME:
        say_result = name_ask(a, (uint8_t)say_b, typed_name);
        break;
    case SAY_KEY:
        say_result = key_wait();
        break;
    case SAY_WAIT:
        steps_wait(a);
        break;
    case SAY_COLOUR:
        tile_colour(TILE_COL + 1 + text_x, TILE_ROW + text_y, (uint8_t)say_b, 1, a);
        break;
    case SAY_WIPE:
        screen_clear();
        break;
    case SAY_KEYS_OFF:
        key_up_wait();
        break;
    }
    return 0;
}
