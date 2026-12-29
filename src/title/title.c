/* The two title screens, the menu for files and the pause. The texts go
 * through say(), because the printer is in another bank. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "input/input.h"
#include "game/parts.h"
#include "game/state.h"
#include "screens/tint.h"
#include "screens/say.h"
#include "title/keep.h"
#include "title/title.h"

#define KEY_NONE 0xFF
#define LINE_ROW 22
#define RESULT(n) ((void *)(uintptr_t)(n))
#define NOTE_STEPS 36

static uint8_t which;           /* 0: the first screen, 1: the second */
static uint8_t held;            /* a key of the last screen is still down */
static uint8_t turn = 6;        /* for the ship of the second screen */
static uint8_t stick;           /* the joystick of the last choice */

/* --- the title screens -----------------------------------------------------*/

static void page_say(void)
{
    say(SAY_WIPE, 0, 0);
    say(SAY_AT, 5, 1);
    say(SAY_INK, TINT_TITLE, 0);
    say(SAY_CODE, 0x1D, 0);
    say(SAY_INK, TINT_WHITE, 0);
    say(SAY_AT, which ? 4 : 1, 14);
    say(SAY_LONG, which ? 7 : 6, 0);
}

void *title_open(void)
{
    which = 0;
    held = 1;
    title_type = 10;
    page_say();
    return 0;
}

/* The second screen has another ship each time. */
static void second(void)
{
    uint8_t n;

    n = (++turn & 7) + 1;
    if (n < 6)
        n += 10;
    title_type = n + 3;
    which = 1;
    held = 1;
    page_say();
}

/* A joystick in port 1 to the left, or its button. With none, the port can read
 * as all ones. */
static uint8_t joystick(void)
{
    uint8_t b = sp_joy1_read();

    return b & 0x20 ? 0 : b & 0x12;
}

/* The choice: space for the keys, or a joystick to the left or its button. A
 * joystick on the keys 6 to 0 is `left` with 6, and one on the cursor keys with
 * 5. Returns the value for OPTION_STICK, or 0xFF for none yet. */
static uint8_t choice(void)
{
    if (joystick())
        return 1;
    if (key_char == '5')
        return 2;
    if (key_char == '6')
        return 3;
    return key_char == ' ' ? 0 : 0xFF;
}

void *title_step(void)
{
    uint8_t n;

    if (held) {
        if (key_char == KEY_NONE && !joystick())
            held = 0;
        return RESULT(TITLE_GOES);
    }
    if (!which) {
        if (key_char == KEY_NONE)
            return RESULT(TITLE_GOES);
        n = key_char;
        if (n == 'Y')
            title_file_menu();
        second();
        return RESULT(n == 'Y' ? TITLE_SCREEN : TITLE_SHIP);
    }
    n = choice();
    if (n == 0xFF)
        return RESULT(TITLE_GOES);
    if (n)
        stick = n;
    options = (options & ~OPTION_STICK) | n;
    say(SAY_KEYS_OFF, 0, 0);
    return RESULT(TITLE_START);
}

/* After a commander is loaded in the station: the second screen. */
void *title_open_second(void)
{
    second();
    return 0;
}

/* --- files -----------------------------------------------------------------*/

#define TEXT_MENU 1
#define TEXT_ERROR 3
#define TEXT_NUMBER 4
#define TEXT_WHO 8
#define TEXT_SAVED 151
#define TEXT_FOUND 214
#define CODE_NOT_FOUND 0xE1

static void note(uint8_t ink, uint8_t text)
{
    say(SAY_ERASE, LINE_ROW, 0);
    say(SAY_INK, ink, 0);
    say(SAY_LONG, text, 0);
    say(SAY_INK, TINT_WHITE, 0);
    sound_beep();
}

static void menu_say(void)
{
    say(SAY_BACK, BACK_BLUE_BAR, 0);
    say(SAY_INK, TINT_WHITE, 0);
    say(SAY_LONG, TEXT_MENU, 0);
}

/* 1 when a commander is loaded. */
static uint8_t load(void)
{
    uint8_t r;
    const char *s;

    say(SAY_NAME, TEXT_WHO, 10);
    r = card_load(typed_name);
    if (r == FILE_MISSING) {
        say(SAY_ERASE, LINE_ROW, 0);
        say(SAY_INK, TINT_BAD, 0);
        for (s = typed_name; *s; ++s)
            say(SAY_CODE, *s, 0);
        say(SAY_CODE, CODE_NOT_FOUND, 0);
        say(SAY_INK, TINT_WHITE, 0);
        sound_beep();
        return 0;
    }
    if (r == FILE_BAD) {
        note(TINT_BAD, TEXT_ERROR);
        return 0;
    }
    memcpy(&cmdr, record + 4, sizeof cmdr);
    commander_keep();
    menu_say();
    note(TINT_GOOD, TEXT_FOUND);
    return 1;
}

static const char not_saved[] = "NOT SAVED";    /* the original cannot fail here */

static void save(void)
{
    uint16_t first, second_;
    const char *s;

    /* An empty name leaves the commander without one, and there is no file. */
    if (!say(SAY_NAME, TEXT_WHO, 10))
        return;
    memcpy(cmdr.name, typed_name, 11);
    memcpy(cmdr.sun, sun, sizeof cmdr.sun);
    record_make();
    if (card_save(cmdr.name) != FILE_DONE) {
        say(SAY_ERASE, LINE_ROW, 0);
        say(SAY_INK, TINT_BAD, 0);
        for (s = not_saved; *s; ++s)
            say(SAY_CODE, *s, 0);
        say(SAY_INK, TINT_WHITE, 0);
        sound_beep();
        return;
    }
    commander_keep();
    menu_say();
    note(TINT_GOOD, TEXT_SAVED);
    competition_make(&first, &second_);
    say(SAY_ERASE, 12, 0);
    say(SAY_AT, 1, 12);
    say(SAY_INK, TINT_LABEL, 0);
    say(SAY_LONG, TEXT_NUMBER, 0);
    say(SAY_INK, TINT_PRICE, 0);
    say(SAY_NUMBER, 0, first);
    say(SAY_NUMBER, 5, second_);
    say(SAY_INK, TINT_WHITE, 0);
}

void *title_file_menu(void)
{
    uint8_t loaded = 0, k;

    menu_say();
    for (;;) {
        k = say(SAY_KEY, 0, 0);
        if (k == '1')
            loaded |= load();
        else if (k == '2')
            save();
        else if (k == '3')
            break;
    }
    sound_beep();
    say(SAY_WAIT, NOTE_STEPS, 0);
    say(SAY_KEYS_OFF, 0, 0);
    return RESULT(loaded);
}

/* --- pause -----------------------------------------------------------------*/

static void key_up(void)
{
    while (key_char != KEY_NONE)
        frame_wait();
}

/* Each option key turns one thing on or off, with a sound. */
static uint8_t option_key(uint8_t k)
{
    switch (k) {
    case 'B':
        options ^= OPTION_SWAP_ALL;
        break;
    case 'D':
        options ^= OPTION_DAMP;
        break;
    case 'F':
        options ^= OPTION_WITCH;
        break;
    case 'K':
        options ^= stick;
        break;
    case 'Q':
        options &= ~OPTION_SOUND;
        break;
    case 'R':
        options ^= OPTION_STOP;
        break;
    case 'S':
        options |= OPTION_SOUND;
        sounds = 0;
        break;
    case 'Y':
        options ^= OPTION_SWAP_PITCH;
        break;
    default:
        return 0;
    }
    return 1;
}

void *title_pause(void)
{
    uint8_t k, n;

    title_again = 0;
    for (;;) {
        key_up();
        while ((k = key_char) == KEY_NONE)
            frame_wait();
        if (k == '1' || k == ' ')
            break;
        if (option_key(k))
            sound_chirp();
    }
    if (k == '1')
        title_again = 1;
    for (n = 0; n < 5; ++n)
        keys[n] = 0;
    return 0;
}
