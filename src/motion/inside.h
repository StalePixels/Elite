/* Inside page motion: turn.asm. */
#ifndef INSIDE_MOTION_H
#define INSIDE_MOTION_H

#include <stdint.h>

extern int8_t m_roll, m_pitch, m_own_roll, m_own_pitch, m_axes[9];
extern uint8_t m_ahead, m_part;
extern int32_t m_place[3];
extern uint16_t m_limit;
void turn_place(int32_t *place) __z88dk_fastcall;
void turn_axes(int8_t *axes) __z88dk_fastcall;
void roll_axes(int8_t *axes) __z88dk_fastcall;
void mix_place(int32_t *place) __z88dk_fastcall;
void mix_axes(int8_t *axes) __z88dk_fastcall;
void cross_axes(void);
void place_of(int32_t *to, const void *from) __z88dk_callee;
uint8_t near_place(int32_t *place) __z88dk_fastcall;
uint8_t near_axes(int8_t *axes) __z88dk_fastcall;

#endif
