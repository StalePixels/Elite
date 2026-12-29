/* The two rows for questions at the bottom of a screen. */
#include <stdint.h>

#include "game/parts.h"
#include "screens/tint.h"
#include "screens/keys.h"
#include "screens/screens.h"
#include "screens/text.h"

uint8_t text_caret;

void prompt_open(void)
{
    text_blank(PROMPT_ROW);
    text_blank(PROMPT_ROW + 1);
    text_x = 0;
    text_y = PROMPT_ROW;
}

uint8_t name_ask(uint8_t text, uint8_t most, char *to)
{
    uint8_t n = 0, c;

    prompt_open();
    text_caps = CAPS_ALL;
    text_ink = TINT_LABEL;
    say_long(text);
    text_ink = TINT_WHITE;
    text_caret = 1;
    for (;;) {
        c = key_wait();
        if (c == KEY_ENTER)
            break;
        if (c == KEY_DELETE) {
            if (n) {
                --n;
                text_back();
            }
            continue;
        }
        if (!(c >= '0' && c <= '9') && !(c >= '@' && c <= 'Z'))
            continue;
        if (n == most)
            break;
        to[n++] = c;
        say_code(c);
    }
    text_caret = 0;
    to[n] = 0;
    draw_line();
    key_up_wait();
    return n;
}
