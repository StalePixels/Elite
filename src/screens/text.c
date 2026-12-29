/* The printer. text.h has the calls.
 *
 * A character goes through say_code or, from a long text, through long_code.
 * Both give letters to letter(), which sets their case, and that gives them to
 * the tilemap or, for justified text, to the line that fills up. */
#include <stdint.h>

#include "game/orig.h"
#include "game/parts.h"
#include "game/state.h"
#include "screens/galaxy.h"
#include "screens/tint.h"
#include "screens/keys.h"
#include "screens/text.h"
#include "screens/tiles.h"

#define LONG_TEXTS 0x92B7
#define SHORT_TEXTS 0x9A9D
#define SHORT_COUNT 0x92
#define PAIRS_SHORT 0xFBC3
#define PAIRS_LONG 0xFBA9
#define RANDOM_WORDS 0xBC76
#define ENDING 0xB96E           /* what makes a people from the name of a planet */

#define ROWS 24
#define COLUMNS 32
#define NO_LETTER '?'

uint8_t text_x, text_y, text_ink, text_caps, text_start, text_one;

/* 1: a long text has long codes. 0: it has the codes of a short one. */
static uint8_t long_codes;
static uint8_t zeros;           /* fill up numbers with zeros */
static uint16_t dice[2];
static uint16_t long_at[256], short_at[SHORT_COUNT];

static void index_make(uint16_t *to, uint16_t from, uint8_t n)
{
    for (; n; --n) {
        *to++ = from;
        while (orig_byte(from++))
            ;
    }
}

void text_setup(void)
{
    index_make(long_at + 1, LONG_TEXTS, 255);
    index_make(short_at, SHORT_TEXTS, SHORT_COUNT);
    long_codes = 1;
}

/* --- places ----------------------------------------------------------------*/

void at_row(uint8_t row)
{
    text_y = row;
    if (row >= ROWS) {
        text_y = 1;
        text_x = 0;
    }
}

void line_part(void)
{
    at_row(text_y + 1);
}

void draw_line(void)
{
    text_start = 1;
    text_x = 0;
    line_part();
}

void at_col(uint8_t col)
{
    text_x = col;
    if (col >= COLUMNS)
        draw_line();
}

void text_blank(uint8_t row)
{
    tile_fill(TILE_COL, TILE_ROW + row, COLUMNS, 1, ' ', TINT_WHITE);
}

void text_wipe(void)
{
    tile_fill(TILE_COL, TILE_ROW, COLUMNS, ROWS, ' ', TINT_WHITE);
    text_x = 0;
    text_y = 1;
}

void text_back(void)
{
    if (!text_x)
        return;
    tile_fill(TILE_COL + text_x, TILE_ROW + text_y, 1, 1, ' ', TINT_WHITE);
    --text_x;
}

static void put(uint8_t c)
{
    if (++text_x >= COLUMNS) {
        text_x = 1;
        line_part();
    }
    /* A space changes nothing: a name can be longer than its column. */
    if (c == ' ')
        return;
    tile_write(TILE_COL + text_x, TILE_ROW + text_y, c, text_ink);
}

/* --- justified text --------------------------------------------------------
 *
 * Characters collect in fill[] from 1 on. The 31st one ends the line: the word
 * that it belongs to moves to the next line, and the spaces of this line get
 * wider, one after the other from the right, until it has 30 characters. A
 * full stop ends a line as it is. */

#define WIDTH 30

static uint8_t justify;
/* WORKAROUND(z88dk #3217): the plain form is two arrays. The assembler warns
 * about the high byte of the address of an array in a bank. */
static uint8_t fill_body[WIDTH + 2], rest_body[WIDTH + 1];
static uint8_t *fill = fill_body;       /* 1 to WIDTH show */
static uint8_t *rest = rest_body;       /* the word for the next line */
static uint8_t rests;
static uint8_t fill_at;         /* the last character in fill */
static uint8_t fill_n;          /* how many since the last end of a line */

static void fill_next(void)
{
    uint8_t i;

    for (i = 0; i < WIDTH; ++i) {
        fill[i + 1] = rest[i];
        rest[i] = ' ';
    }
    fill_at = fill_n = rests;
    rests = 0;
}

static void fill_show(void)
{
    uint8_t i;

    for (i = 1; i <= WIDTH; ++i)
        put(fill[i]);
    draw_line();
    text_start = 0;
    fill_next();
}

/* The space before `at`. After the first one of the line it goes on with the
 * last. */
static uint8_t space_before(uint8_t at)
{
    do {
        if (--at == 0)
            at = WIDTH;
    } while (fill[at] != ' ');
    return at;
}

static void fill_put(uint8_t c)
{
    uint8_t at, i, n;

    fill[++fill_at] = c;
    if (c == '.') {
        fill_show();
        return;
    }
    if (++fill_n <= WIDTH)
        return;
    if (c != ' ') {
        at = space_before(fill_at);
        rests = WIDTH + 1 - at;
        for (i = 0; i < rests; ++i)
            rest[i] = fill[at + 1 + i];
        for (i = at; i <= WIDTH; ++i)
            fill[i] = 0;
        /* n is the length of the line with one more space. */
        for (n = at; n <= WIDTH; ++n) {
            at = space_before(at);
            for (i = n; i > at; --i)
                fill[i] = fill[i - 1];
        }
    }
    fill_show();
}

static void justify_on(void)
{
    uint8_t i;

    for (i = 0; i < WIDTH; ++i)
        rest[i] = ' ';
    rests = 0;
    justify = 1;
    fill_next();
}

static void justify_off(void)
{
    if (justify && fill_n)
        fill_show();
    justify = 0;
}

/* --- letters and codes -----------------------------------------------------*/

static void letter(uint8_t c)
{
    if (c >= 'A' && c <= 'Z') {
        if (text_caps != CAPS_ALL) {
            if (text_one)
                text_one = text_start = 0;
            else if (!text_start || text_caps == CAPS_NONE) {
                text_start = 0;
                c += 'a' - 'A';
            } else
                text_start = 0;
        }
    } else
        text_start = 1;
    if (justify)
        fill_put(c);
    else
        put(c);
}

static void pair(uint16_t at)
{
    uint8_t c;

    letter(orig_byte(at));
    c = orig_byte(at + 1);
    if (c != NO_LETTER)
        letter(c);
}

static void short_text(uint8_t n)
{
    uint16_t at = short_at[n];
    uint8_t c;

    while ((c = orig_byte(at++)))
        say_code(c);
}

static void name(const char *s)
{
    while (*s)
        say_code((uint8_t)*s++);
}

static void control(uint8_t c)
{
    char first[9];

    switch (c) {
    case 1:
        say_number(cmdr.galaxy + 1, 2, 0);
        break;
    case CODE_HERE:
        text_one = 1;
        name(here_name);
        break;
    case CODE_CHOSEN:
        text_one = 1;
        name(chosen.name);
        break;
    case CODE_COMMANDER:
        name(cmdr.name);
        break;
    case CODE_FUEL:
        say_label(0x69);
        say_code(' ');
        say_number(cmdr.fuel, 0, 1);
        say_line(SHORT(0x23));
        break;
    case CODE_CAPS:
        text_caps = CAPS_ALL;
        break;
    case CODE_CASH:
        say_label(SHORT(0x25));
        say_money(cmdr.cash_high, cmdr.cash_low);
        say_line(SHORT(0x42));
        break;
    case CODE_MIXED:
        text_caps = CAPS_MIXED;
        break;
    case 9:
        draw_line();
        break;
    case 10:
        long_codes = 1;
        break;
    case 11:
        seeds_name(cmdr.seeds, first);
        name(first);
        break;
    }
}

void say_code(uint8_t c)
{
    if (c < 14)
        control(c);
    else if (c < 32)
        short_text(c + 0x72);
    else if (c < 96)
        letter(c);
    else if (c < 128)
        short_text(c);
    else if (c < 160)
        pair(PAIRS_SHORT + ((uint16_t)(c - 128) << 1));
    else
        short_text(c - 160);
}

void text_random(void)
{
    dice[0] = chosen.seed[1];
    dice[1] = chosen.seed[2];
}

static uint8_t dice_roll(void)
{
    uint16_t low = dice[0], sum;
    uint8_t carry = (uint8_t)low >> 7;

    /* Only the low byte is doubled. */
    low = (low & 0xFF00) | (uint8_t)((uint8_t)low << 1);
    sum = dice[1] + low + carry;
    dice[0] = sum;
    dice[1] = low;
    return (uint8_t)(sum >> 8);
}

/* A name that nobody has: 1 to 4 pairs. */
static void name_random(void)
{
    uint8_t n, i, c;
    uint16_t at;

    text_one = 1;
    for (n = (dice_roll() & 3) + 1; n; --n) {
        at = PAIRS_LONG + 2 + (dice_roll() & 0x3E);
        for (i = 0; i < 2; ++i) {
            c = orig_byte(at++);
            if (c != NO_LETTER)
                say_code(c);
        }
    }
}

/* The people of the planet. In justified text a vowel at the end of the name
 * goes away. */
static void name_people(void)
{
    const char *s = chosen.name;
    uint16_t at = ENDING;
    char c = 0;

    text_one = 1;
    name(s);
    while (*s)
        c = *s++;
    if (justify && (c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U')) {
        --fill_at;
        --fill_n;
    }
    while ((c = orig_byte(at++)))
        say_code((uint8_t)c);
}

static void long_control(uint8_t c)
{
    switch (c) {
    case 1:
        text_caps = CAPS_ALL;
        break;
    case 2:
        text_caps = CAPS_MIXED;
        break;
    case 3:
    case 4:
        control(c);
        break;
    case 5:
        long_codes = 1;
        break;
    case 6:
        long_codes = 0;
        break;
    case 7:
        sound_beep();
        break;
    case 8:
        text_x = 4;
        text_one = 1;
        break;
    case 9:
        text_wipe();
        break;
    case 10:
        line_part();
        break;
    case 12:
        draw_line();
        break;
    case 13:
        text_caps = CAPS_NONE;
        break;
    case 14:
        justify_on();
        break;
    case 15:
        justify_off();
        break;
    case 16:
        control(11);
        break;
    case 17:
        name_people();
        break;
    case 18:
        name_random();
        break;
    case 19:
        text_one = 1;
        break;
    case 21:
        prompt_open();
        break;
    case 22:
        steps_wait(20);
        break;
    case 23:
        at_row(10);
        break;
    case 24:
        steps_wait(36);
        break;
    case 25:
        say_long(216);
        steps_wait(36);
        break;
    case 29:
        at_row(6);
        break;
    }
}

static void long_code(uint8_t c)
{
    uint8_t n, r;

    if (!long_codes)
        say_code(c);
    else if (c < 32)
        long_control(c);
    else if (c < 91)
        letter(c);
    else if (c < 129) {
        n = orig_byte(RANDOM_WORDS + c - 91);
        r = dice_roll();
        if (r == 255)           /* still the last of the 5 */
            r = 254;
        for (; r >= 51; r -= 51)
            ++n;
        say_long(n);
    } else if (c < 215)
        say_long(c);
    else
        pair(PAIRS_LONG + ((uint16_t)(c - 215) << 1));
}

void say_long(uint8_t n)
{
    uint16_t at = long_at[n];
    uint8_t c;

    while ((c = orig_byte(at++)))
        long_code(c);
}

/* --- numbers ---------------------------------------------------------------*/

static const uint16_t tens[] = { 10000, 1000, 100, 10, 1 };

void say_number(uint16_t v, uint8_t width, uint8_t point)
{
    uint8_t n = 5, i, d, shown = 0;

    while (n > 1 && v < tens[5 - n])
        --n;
    if (point && n == 1)
        n = 2;
    for (; width > n; --width)
        say_code(zeros ? '0' : ' ');
    for (i = 0; i < 5; ++i) {
        for (d = '0'; v >= tens[i]; v -= tens[i])
            ++d;
        if (i == 4 && point) {
            if (!shown)
                say_code('0');
            say_code('.');
        } else if (d != '0')
            shown = 1;
        if (shown || i == 4)
            say_code(d);
    }
}

void say_zeros(uint16_t v, uint8_t width)
{
    zeros = 1;
    say_number(v, width, 0);
    zeros = 0;
}

void say_money(uint16_t high, uint16_t low)
{
    if (!high) {
        say_number(low, 7, 1);
        return;
    }
    say_number(high, 3, 0);
    zeros = 1;
    say_number(low, 4, 1);
    zeros = 0;
}

/* --- for the screens -------------------------------------------------------*/

void say_codes(const char *s)
{
    while (*s)
        say_code((uint8_t)*s++);
}

void say_line(uint8_t c)
{
    say_code(c);
    draw_line();
}

void say_ink(uint8_t c, uint8_t ink)
{
    uint8_t old = text_ink;

    text_ink = ink;
    say_code(c);
    text_ink = old;
}

void say_label(uint8_t c)
{
    say_ink(c, TINT_LABEL);
    say_ink(':', TINT_LABEL);
}

void say_long_label(uint8_t n)
{
    uint8_t old = text_ink;

    text_ink = TINT_LABEL;
    say_long(n);
    say_code(':');
    text_ink = old;
}
