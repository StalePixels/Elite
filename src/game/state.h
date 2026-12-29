/* The state of the game, in main memory. The rules change it, and the view,
 * the panel, the screens and the sound read it.
 *
 * Ships and commander have the layout of the original, because their first
 * values come from the player's file. A coordinate is a sign and a magnitude:
 * bit 7 of the last byte is the sign. docs/map.md has every field.
 */
#ifndef STATE_H
#define STATE_H

#include <stdint.h>

typedef struct {
    uint16_t lo;                /* low 16 bits of the magnitude */
    uint8_t hi;                 /* bit 7 the sign, bits 0 to 6 the high bits */
} coord_t;

typedef struct {
    coord_t pos[3];             /* x, y, z */
    uint16_t nose[3], roof[3], side[3];     /* bit 15 the sign */
    uint8_t speed;
    int8_t accel;
    uint8_t roll, pitch;        /* bit 7 no end, bit 6 direction, 0-3 passes */
    uint8_t burst;              /* 0x1F */
    uint8_t flags;              /* 0x20, SHIP_ */
    uint8_t role;               /* 0x21, ROLE_ */
    uint8_t energy;             /* 0x22, 0: the slot is free */
    uint16_t shape;             /* 0x23, address of the ship in the original */
    uint8_t mind;               /* 0x25 */
    uint8_t kind;               /* 0x26, KIND_ */
} ship_t;                       /* 0x27 bytes */

#define SLOTS 8
#define SLOT_STATION 0
#define SLOT_OWN 7              /* our missile, or the ship of the title */

#define SHIP_MISSILES 0x07
#define SHIP_FIRES 0x08
#define SHIP_HIT 0x10
#define SHIP_BURNS 0x20
#define SHIP_THINKS 0x40
#define SHIP_POD 0x80

#define ROLE_FAST 0x01
#define ROLE_HUNTER 0x02
#define ROLE_HOSTILE 0x04
#define ROLE_DOCKS 0x08
#define ROLE_CRIME 0x60

#define KIND_MISSILE 0x01
#define KIND_SCOOP 0x02
#define KIND_STATION 0x04
#define KIND_NO_STOP 0x08
#define KIND_TURNS 0x20
#define KIND_MISSION 0x40
#define KIND_LOST 0x80          /* the station: destroyed */

typedef struct {
    char name[11];
    uint8_t legal;
    uint8_t kills[3];
    uint16_t jumps;
    uint8_t galaxy;
    uint16_t cash_high, cash_low;
    uint8_t market;
    uint8_t hold[17];
    uint8_t space;
    uint8_t laser[4];
    uint8_t nova;
    uint8_t fuel, missiles, bay, ecm, unused[2], scoops, pod, bomb, unit,
        docker, drive;
    uint8_t unused2[2];
    uint8_t seeds[6];
    uint8_t here[6];            /* here[1] is y, here[3] is x */
    uint8_t tech, government;
    uint8_t stock[17];
    uint8_t mission, missions;
    uint8_t sun[9];
} commander_t;                  /* 0x66 bytes */

extern ship_t ships[SLOTS];
extern coord_t sun[3], planet[3];
extern commander_t cmdr;

/* View and danger */
#define VIEW_FRONT 0
#define VIEW_REAR 1
#define VIEW_LEFT 2
#define VIEW_RIGHT 3            /* 4 and up is a screen of text or a chart */
#define DANGER_DOCKED 0
#define DANGER_RED 2
#define DANGER_GREEN 4
#define DANGER_YELLOW 6
#define DANGER_FLASH 0x63
extern uint8_t view, danger;
extern uint8_t witch;           /* in witchspace */
extern uint8_t dead;

/* Our ship. A turn rate has its sign in bit 15; the rules use the high byte.
 * controls_frame changes the three in the interrupt, 50 times a second. */
extern uint16_t rate_roll, rate_pitch, rate_speed;
extern uint8_t my_roll, my_pitch, my_speed;     /* those of this pass */
extern uint8_t shield_front, shield_rear, bank[4];      /* 0 to 0xA0 */
extern uint8_t laser_heat, cabin_heat, altitude;
extern uint8_t missile_state;   /* 0 off, 1 armed, 2 locked */
extern uint8_t missile_target;  /* 8 less the slot */
extern uint8_t ecm_time;
extern uint8_t near_station, near_sun, near_planet, scooping, docker_on;
extern uint8_t compass[3];      /* x, y (bit 7 the sign), behind */
extern uint8_t in_sights;       /* 8 less the slot, or 0. The rules find it */
extern uint8_t firing;          /* our laser fired in this pass */
extern uint8_t cloaked;         /* 0xDA0C, the ship of the mission */

/* Time. A pass of the rules lasts pass_length steps of 1/50 s: as long as the
 * original takes for the same scene, with its drawing. pass_step is how many of
 * them have gone since the last pass. The view shows everything moved on by
 * pass_step / pass_length of the next pass, so motion is smooth and joins at
 * each pass. */
extern volatile uint8_t pass_step;
extern uint8_t pass_length;
#define PASS_PARTS 64           /* the part of a pass that is over, in 1/64 */
uint8_t pass_part(uint8_t step) __z88dk_fastcall;
extern uint8_t pass_count;      /* 0xDA0E */

/* Keys: the five bytes of 0xFC0E, the last character and the options. */
extern uint8_t keys[5];
extern uint8_t key_char;        /* 0xFF: none */
#define OPTION_SOUND 0x80
#define OPTION_WITCH 0x40
#define OPTION_SWAP_PITCH 0x20
#define OPTION_SWAP_ALL 0x10
#define OPTION_DAMP 0x08
#define OPTION_STOP 0x04
#define OPTION_STICK 0x03
extern uint8_t options;

/* What happened, for the sound: the bits of 0x707D. */
#define SOUND_BOMB 0x01
#define SOUND_MISSILE 0x02
#define SOUND_BURST 0x04
#define SOUND_HIT 0x08
#define SOUND_LASER 0x10
#define SOUND_ECM 0x20
#define SOUND_HURT 0x40
extern uint8_t sounds;

/* A message at the bottom of the view: 9 that wait, and the one that shows. */
extern uint8_t messages[9][2];  /* column with bit 7 when it waits, text */
extern uint8_t message_time, message_col, message_text, message_name;
extern uint16_t message_number;
extern uint8_t countdown;       /* passes to the jump, 0: none */
extern uint8_t jump_kind;       /* 1 near, 2 to the next galaxy */

/* The system under the cursor. */
typedef struct {
    uint16_t seed[3];
    uint8_t x, y, economy, government, tech, population;
    uint16_t productivity, distance;
    char name[9];
} system_t;
extern system_t chosen;
extern char here_name[9];
extern uint16_t price[17];
extern uint8_t fuel_price;

#endif
