/* Keys and waits. keys.h has the calls. controls_frame sets key_char in the
 * interrupt. */
#include <stdint.h>

#include "game/parts.h"
#include "game/state.h"
#include "screens/keys.h"
#include "screens/tint.h"
#include "screens/screens.h"
#include "screens/text.h"
#include "screens/tiles.h"

void steps_wait(uint8_t n)
{
    for (; n; --n)
        frame_wait();
}

void keys_off(void)
{
    uint8_t i;

    for (i = 0; i < 5; ++i)
        keys[i] = 0;
}

void key_up_wait(void)
{
    while (key_char != KEY_NONE)
        frame_wait();
    keys_off();
}

static void caret(uint8_t code)
{
    if (text_x < 31)
        tile_write(TILE_COL + 1 + text_x, TILE_ROW + text_y, code, TINT_KEY);
}

uint8_t key_wait(void)
{
    uint8_t old = key_char, n, c;

    for (n = 20; n && key_char == old && old != KEY_NONE; --n)
        frame_wait();
    keys_off();
    n = 0;
    while ((c = key_char) == KEY_NONE) {
        if (text_caret)
            caret(n & 16 ? ' ' : TILE_CARET);
        ++n;
        frame_wait();
    }
    if (text_caret)
        caret(' ');
    return c;
}
