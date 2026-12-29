/* What the files of the sound share. All of it is in main memory. */
#ifndef SOUND_INSIDE_H
#define SOUND_INSIDE_H

#include <stdint.h>

/* The samples follow each other from this page on. They are read with two pages
 * at 0xC000. The short sounds are first, all inside the first two pages. */
#define SAMPLES_PAGE (SOUND_PAGE + 1)

/* The code that writes to the copper's list, made by send_make, is in the second
 * half of SOUND_PAGE, with a frame of silence behind it. This is its address in
 * slot 3. */
#define SILENCE 0x7C00

#define REST 0x80               /* what a DAC gets for silence */
#define LAG 60                  /* the right side of a long sound is this late */
#define FRAME_MAX 160           /* the most samples in a frame */
#define PAD (2 * FRAME_MAX + LAG + 4)   /* silence behind each sound */

/* The sounds: 0 to 6 are the bits of `sounds`. */
#define TUNE_CHIRP 7
#define TUNE_LONG 8             /* and the three after it */
#define TUNES 12
extern uint16_t tune_at[TUNES];         /* offset from SAMPLES_PAGE */
extern uint16_t tune_length[TUNES];

/* A frame's samples at 50 and at 60 Hz, and the AY's periods of the beeps. */
extern uint8_t samples_50, samples_60, beep_period, lock_period;

void ay(uint8_t reg, uint8_t value) __z88dk_callee __preserves_regs(d,e,iyl,iyh);

void *sound_make(void);         /* setup.c, in SOUND_PAGE */

/* send.asm. A lane is a DAC register in the list: the middle with one, two or
 * three sounds at a time, left, right. */
#define LANES 5
#define LANE_LEFT 3
#define LANE_RIGHT 4
extern uint16_t send_from[3];   /* the samples of the three sounds */
extern uint8_t send_first;      /* the entry of the list to write first */
extern uint8_t send_tail;       /* samples of a frame, less 128 */
void send_lane(uint8_t lane) __z88dk_fastcall;
void send_make(void);           /* the code and the list; starts the copper. In SOUND_PAGE */
void send_map(uint8_t page) __z88dk_fastcall;   /* slots 6 and 7 */

#endif
