/* The original's data, read by its address in the running game. Main memory:
 * these change MMU 7 and put it back, and can be called from any bank. */
#ifndef ORIG_H
#define ORIG_H

#include <stdint.h>

uint8_t orig_byte(uint16_t address) __z88dk_fastcall;
uint16_t orig_word(uint16_t address) __z88dk_fastcall;
/* Copies n bytes, 1 or more, to memory below 0xE000 that is no bank's second half. */
void orig_copy(void *to, uint16_t address, uint16_t n);

#endif
