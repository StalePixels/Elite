/* What the files of the flight bank share. Nothing here is for other parts:
 * flight.h has that.
 *
 * A ship is known by its slot, or by its tag, which is 8 less the slot. The
 * tag is what in_sights, missile_target and the mind of a missile hold.
 */
#ifndef FLIGHT_INNER_H
#define FLIGHT_INNER_H

#include <stdint.h>

#ifndef __SDCC
#define __preserves_regs(...)
#endif

#include "game/state.h"
#include "game/parts.h"
#include "game/rnd.h"
#include "game/orig.h"
#include "flight/flight.h"

/* A ship of the original's table, byte for byte. docs/map.md has the fields. */
typedef struct {
    uint8_t drops;              /* canisters, and what it is when scooped */
    uint8_t size;
    uint8_t aim;                /* chance of a shot, of 256 */
    uint8_t counts[3];
    uint8_t top;                /* highest speed */
    uint8_t energy;
    uint8_t bounty[2];
    uint8_t arms;               /* missiles, and what else it launches */
    uint8_t dot;                /* distance from which it is a dot */
    uint8_t lists[6];
    uint8_t role;
    uint8_t shift, gun;
    uint8_t worth[2];
} head_t;

/* The high byte of a word in memory. The low byte of a direction never changes,
 * and the way of a ship along its nose depends on it. */
#define HI(w) (((uint8_t *)&(w))[1])
#define LO(w) (((uint8_t *)&(w))[0])

/* 8 by 8 bits. The compiler uses the MUL of the Next only when both are bytes. */
#define MUL(a, b) ((uint16_t)((uint8_t)(a) * (uint8_t)(b)))

#define TYPES 19
#define TYPE_STATION 0          /* from 0, as the original's code counts */
#define TYPE_MISSILE 1
#define TYPE_POD 2
#define TYPE_PLATE 3
#define TYPE_CANISTER 4
#define TYPE_SPLINTER 5
#define TYPE_ASTEROID 6
#define TYPE_ROCK 7
#define TYPE_VIPER 8
#define TYPE_TRADER 9
#define TYPE_MISSION 13
#define TYPE_FER 14
#define TYPE_THARGOID 15
#define TYPE_PACK 16
#define TYPE_THARGON 18

extern head_t heads[TYPES];
#ifdef __SDCC
head_t *heads_at(void) __preserves_regs(a,b,c,d,e,iyh,iyl);  /* fast.asm: no warning for an address in a bank */
#else
#define heads_at() heads
#endif
extern head_t *head_of[SLOTS];  /* of the ship in each slot */

/* The direction that a ship wants to go, for think.c. The two tables are in
 * main memory: the linker warns about the high byte of an address in a bank. */
extern uint16_t way[3];

/* --- maths.c -------------------------------------------------------------- */
/* On the Next, these and shear of move.c are in fast.asm. */
uint16_t mul8(uint8_t a, uint8_t b) __z88dk_callee __preserves_regs(b,c,iyh,iyl);
uint8_t mul8_high(uint8_t a, uint8_t b) __z88dk_callee __preserves_regs(b,c,iyh,iyl);
uint8_t sm_add(uint8_t v, uint8_t sign, uint8_t m) __z88dk_callee __preserves_regs(iyh,iyl);
uint8_t sm_turn(uint8_t v, uint8_t by, uint8_t rate) __z88dk_callee __preserves_regs(iyh,iyl);
uint16_t div16(uint16_t n, uint8_t low, uint16_t d) __z88dk_callee __preserves_regs(iyh,iyl);
uint8_t div8(uint16_t n, uint8_t d) __z88dk_callee __preserves_regs(e,iyh,iyl);
uint8_t shear(coord_t *to, const coord_t *from, uint8_t rate) __z88dk_callee;
uint8_t project(uint16_t v, uint16_t depth) __z88dk_callee __preserves_regs(iyh,iyl);
uint16_t root(uint16_t n);
uint16_t sm_less(uint16_t a, uint16_t b);
uint8_t dot_of(const uint16_t *a, const uint16_t *b) __z88dk_callee;
uint16_t unit(uint16_t *v);

/* --- move.c --------------------------------------------------------------- */
void turn_about_us(coord_t *p);
/* On the Next, these are in fast.asm. */
void turn_directions(uint16_t *v, uint8_t roll, uint8_t half) __z88dk_callee;
void turn_own(uint16_t *nose, uint8_t roll, uint8_t pitch) __z88dk_callee;
void ship_square(ship_t *s) __z88dk_fastcall;   /* roof square to the nose */
void make_length(uint16_t *v) __z88dk_fastcall;
void side_make(ship_t *s) __z88dk_fastcall;
void ship_advance(ship_t *s) __z88dk_fastcall;

uint8_t ship_move(ship_t *s);   /* 0 when it went out of reach */
void ship_true(ship_t *s);      /* the same, and the lengths */

/* --- ships.c --------------------------------------------------------------- */
extern ship_t *made;            /* the last ship that ship_make made */
uint8_t slot_find(void);        /* 1 to 6, or 0 when all are in use */
void ship_make(uint8_t slot, uint8_t type);
/* The launches below give 1, or 0 when there was no room. */
uint8_t launch_missile(ship_t *from);
uint8_t launch_ours(uint8_t target);
uint8_t launch_ship(ship_t *from, uint8_t what);
uint8_t launch_canister(ship_t *from);
uint8_t launch_pod(ship_t *from);
uint8_t break_up(ship_t *from, uint8_t type);
uint8_t debris(uint8_t type);
void our_pod(void);
void thargoids(void);
void visitors(void);            /* new ships by chance */

/* --- think.c --------------------------------------------------------------- */
void ship_think(ship_t *s, head_t *h);
void missile_think(ship_t *s, head_t *h);

/* --- ships_pass.c ----------------------------------------------------------- */
extern uint8_t tag;             /* of the ship whose turn it is */
extern uint8_t drain;           /* energy that this pass takes from the banks */
extern uint8_t hurt_front, hurt_rear;
extern uint8_t others;          /* a ship other than the station is here */
extern uint8_t any_ship;
extern uint8_t blocked;         /* a ship stops the in-system jump */
extern uint8_t thinkers;        /* ships that think */
extern uint8_t angry;           /* the police and the station are after us */
extern uint8_t bombing;
extern uint8_t last_top;        /* highest speed of the last ship */
extern uint8_t at_dock;         /* we flew in */
extern uint8_t other_ways;      /* turns the ships that are launched */
extern uint16_t work;           /* what the original draws in this pass */
#define WORK_STEP 36            /* of `work` in 1/50 s */
uint8_t in_front(const coord_t *pos);   /* of the view that is on */
void ships_pass(void);
void ship_gone(ship_t *s);
void ships_clear(void);

/* --- ours.c ------------------------------------------------------------------ */
void guns_and_ecm(void);
void missile_keys(void);
void bomb_key(void);
uint8_t pod_key(void);          /* 1 when the pod is home */
void damage_and_recharge(void);
void distances(void);
void kill_add(uint16_t n);
void nova_grow(void);
void nova_seen(void);           /* the first size of the nova, and nova_grow */
void ours_reset(void);          /* new shields, energy and instruments */
extern uint8_t pod_time;

/* --- talk.c -------------------------------------------------------------------- */
#define SAY_NO_ROOM 0
#define SAY_MISSILE 1
#define SAY_UNLOCKED 2
#define SAY_LOST 3
#define SAY_BOUNTY 4
#define SAY_SCOOPED 5
#define SAY_KILLS 6
#define SAY_FUEL 8
#define say(n) (messages[n][0] |= 0x80)
void talk_clear(void);
void talk_pass(void);
uint8_t count_down(void);       /* 1 when the countdown is over */
void talk_show(uint8_t col, uint8_t text);
void fuel_set(uint8_t n);
void fuel_lose(void);

/* --- jump.c -------------------------------------------------------------------- */
void jump_keys(void);
extern uint8_t dock_blocked;    /* 0x7C39: a jump key was used */
extern uint8_t tunnel_due;      /* 0xA80B: the arrival is not done yet */

/* --- pass.c -------------------------------------------------------------------- */
void pass_end(void);            /* all of a pass in space after the messages */
void pass_last(void);           /* the last step of every pass */
void controls_reset(void);

#endif
