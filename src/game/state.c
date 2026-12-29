/* The state of the game. state.h says what each part is. */
#include <stdint.h>

#include "game/state.h"

ship_t ships[SLOTS];
coord_t sun[3], planet[3];
commander_t cmdr;
uint8_t view, danger;
uint8_t witch;
uint8_t dead;
uint16_t rate_roll, rate_pitch, rate_speed;
uint8_t my_roll, my_pitch, my_speed;
uint8_t shield_front, shield_rear, bank[4];
uint8_t laser_heat, cabin_heat, altitude;
uint8_t missile_state;
uint8_t missile_target;
uint8_t ecm_time;
uint8_t near_station, near_sun, near_planet, scooping, docker_on;
uint8_t compass[3];
uint8_t in_sights;
uint8_t firing;
uint8_t cloaked;
volatile uint8_t pass_step;
uint8_t pass_length = 8;
uint8_t pass_count;
uint8_t keys[5];
uint8_t key_char;
uint8_t options;
uint8_t sounds;
uint8_t messages[9][2];
uint8_t message_time, message_col, message_text, message_name;
uint16_t message_number;
uint8_t countdown;
uint8_t jump_kind;
system_t chosen;
char here_name[9];
uint16_t price[17];
uint8_t fuel_price;

uint8_t pass_part(uint8_t step) __z88dk_fastcall
{
    return step >= pass_length ? PASS_PARTS : (uint16_t)step * PASS_PARTS / pass_length;
}
