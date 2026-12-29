/* The clock: the interrupt of the video, turned into steps of 1/50 s. */
#ifndef CLOCK_H
#define CLOCK_H

#include <stdint.h>

extern volatile uint8_t clock_frames;   /* frames of the video, 50 or 60 a second */
extern volatile uint16_t clock_steps;   /* 1/50 s since the start */
extern uint8_t clock_flies;     /* 1: pass_step counts, and the controls work */

uint16_t clock_now(void);
/* A pass begins now, and the clock flies. */
void clock_restart(void);
/* 1 when a pass is due, and takes its time off pass_step. */
uint8_t clock_pass_due(void);

void clock_start(void);         /* interrupts on, from here to the end */

#endif
