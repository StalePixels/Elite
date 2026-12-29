/* The way into the bank of the screens. say.h has the call. */
#include <stdint.h>

#include "mem/mem.h"
#include "game/pages.h"
#include "game/parts.h"
#include "screens/say.h"

uint8_t say_what, say_a, say_result;
uint16_t say_b;
char typed_name[11];
uint8_t text_number, text_col, text_row;

uint8_t say(uint8_t what, uint8_t a, uint16_t b)
{
    say_what = what;
    say_a = a;
    say_b = b;
    sp_far16(say_run, SP_BANK16(SCREENS_BANK));
    return say_result;
}
