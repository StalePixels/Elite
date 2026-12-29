/* What each part gives to the loop. All but the sound are in a bank: main
 * memory calls them with sp_far16. No part calls into another one. */
#ifndef PARTS_H
#define PARTS_H

#include <stdint.h>

/* --- flight, bank 17 ------------------------------------------------------ */
void *flight_new_game(void);    /* the first commander, and all state of a start */
void *flight_launch(void);      /* 0x7B68: out of the station */
void *flight_pass(void);        /* one pass of the rules in flight */
void *flight_dock(void);        /* what docking does to the state, 0x7AF8 on */
void *flight_jump(void);        /* the countdown is over: 0xD610 to 0xD831 */
void *flight_title_ship(void);  /* puts type title_type in slot 7, 0xF5D8 */
void *flight_title_turn(void);  /* turns it by one pass, 0xDFDD */
extern uint8_t title_type;      /* from 1, as in docs/map.md */
/* flight/flight.h has the rest: flight_arrive, more bits of asks, and the
 * order of the calls for a jump and in the station. */
/* What the pass asks of the loop, bits. The loop clears them. */
#define ASK_DOCK 0x01
#define ASK_JUMP 0x02
#define ASK_DEATH 0x04
#define ASK_WARP 0x08           /* the in-system jump was made: stars */
#define ASK_LAUNCH 0x10         /* the key in the station: set by the loop */
extern uint8_t asks;

/* --- view, bank 16 --------------------------------------------------------- */
void *view_setup(void);         /* tables and ships, once */
void *view_reset(void);         /* new stars, both buffers dirty */
void *view_draw(void);          /* rows 0 to 127 of the hidden buffer */
void *view_ring_draw(void);     /* a picture of a tunnel: ring_kind, ring_time */
void *view_title_draw(void);    /* the ship of the title */
extern uint8_t ring_kind;       /* 0 launch and docking, 1 hyperspace */
extern uint16_t ring_time;      /* 1/50 s since it began */

/* --- panel, bank 19 -------------------------------------------------------- */
void *panel_setup(void);        /* sprite patterns, once */
void *panel_enter(void);        /* the board in both buffers, all dials */
void *panel_draw(void);         /* dials that changed: the hidden buffer, both in turn */
void *panel_sprites(void);      /* scanner, compass, sights: right after a flip */
void *panel_leave(void);        /* no sprites */

/* --- screens, bank 18 ------------------------------------------------------- */
void *screen_setup(void);       /* tilemap, font, cursor: once, after panel_setup */
/* Shows screen `view` (4 and up), 0xA7DA. 4 to 6 return when the player is done
 * with them, with `view` at the screen that shows then. */
void *screen_open(void);
void *screen_step(void);        /* once a frame while one shows: keys, cursor */
void *screen_flight_text(void); /* each pass in a space view: its name, messages, countdown */
void *screen_clear(void);       /* no text on the tilemap */
void *screen_text(void);        /* long text text_number at text_col, text_row */
void *galaxy_find(void);        /* TT111, 0xACC7: the system at the cursor */
void *galaxy_market(void);      /* 0xAE96 */
void *galaxy_start(void);       /* chosen, here_name, price for a new or loaded cmdr */
void *galaxy_next(void);        /* 0xAC56: the seeds of the next galaxy */
/* These fill the screen and wait for a key. */
void *screen_offer(void);       /* 0xD219: cmdr.mission is 1 or 2 when we dock */
void *screen_won(void);         /* 0xD243: cmdr.mission is 5 when we dock */
void *screen_end(void);         /* 0xD1EC: long text text_number, then the title */
void *screen_docked_jump(void); /* 0xD5D6: H in the station; the status comes next */
extern uint8_t text_number, text_col, text_row;

/* --- title, bank 22 ---------------------------------------------------------- */
/* title_open writes the texts over the view and sets title_type. Then the loop
 * draws a picture of the ship and calls title_step, once a frame. */
void *title_open(void);
void *title_open_second(void);  /* the same for the second screen, after a load */
void *title_step(void);
#define TITLE_GOES 0
#define TITLE_SHIP 1            /* title_type is new: call flight_title_ship */
#define TITLE_SCREEN 2          /* the same, and Layer 2 has other pictures now */
#define TITLE_START 3           /* the game starts */
void *title_file_menu(void);    /* load and save, 0xD2E4. Returns 1 after a load */
void *title_pause(void);        /* 0x8F68: sets title_again for key 1 */
extern uint8_t title_again;

/* --- sound, main memory ------------------------------------------------------ */
void sound_setup(void);
void sound_frame(void);         /* the interrupt, 50 times a second */
void sound_video(void);         /* the interrupt, first and in every one, at 60 Hz too */
void sound_stop(void);          /* silence now: pause, end of a scene, before a load */
void sound_beep(void);          /* 0xAF39 */
void sound_lock(void);          /* 0xA728: the missile has its target */
void sound_chirp(void);         /* 0x9009: the pause */
void sound_long(uint8_t n) __z88dk_fastcall;    /* 0 to 3: 0x9030, 0x903B, 0x9046, 0x9051 */
extern uint8_t sound_busy;      /* a long sound plays */

/* --- main memory ---------------------------------------------------------------- */
void frame_wait(void);          /* until the next 1/50 s */
void flip(void);                /* the hidden buffer is shown from the next frame on */
extern uint8_t hidden_bank;     /* first 16K bank of the hidden buffer */
void tile_write(uint8_t col, uint8_t row, uint8_t code, uint8_t colour);
void tile_fill(uint8_t col, uint8_t row, uint8_t w, uint8_t h, uint8_t code, uint8_t colour);
void controls_frame(void);      /* the interrupt: keys, joystick, turn rates */

#endif
