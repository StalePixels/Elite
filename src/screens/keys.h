/* Keys and waits of the screens. */
#ifndef KEYS_H
#define KEYS_H

#include <stdint.h>

#define KEY_NONE 0xFF
#define KEY_ENTER 0x0D
#define KEY_DELETE 0xFE

void steps_wait(uint8_t n);     /* 1/50 s each */
void keys_off(void);            /* forgets the keys of the game */
/* The next key. One that is still down counts again after 20 steps. A block
 * blinks at the place of the next character. */
uint8_t key_wait(void);
void key_up_wait(void);         /* until no key is down */

void prompt_open(void);         /* 0xB0BC: rows 21 and 22 are empty */
/* 0xB11D: asks with long text `text`. Returns the length of the answer. */
uint8_t name_ask(uint8_t text, uint8_t most, char *to);

#endif
