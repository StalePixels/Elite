/* Layer 2 as a whole. Main memory. */
#ifndef VIDEO_H
#define VIDEO_H

#include <stdint.h>

void video_setup(void);         /* layers, priorities and the palette `game` */
void video_black(void);         /* both buffers are empty */
/* Space has a colour for a moment. n is a colour of the original's view, 0x9287. */
void video_flash(uint8_t n) __z88dk_fastcall;
void video_flash_step(void);    /* once for each picture */

#endif
