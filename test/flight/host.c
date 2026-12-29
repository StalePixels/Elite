/* The rules in flight for this computer, for lockstep.py. All files are one
 * here, so the test can read the state that they keep to themselves.
 *
 * The random numbers, the stardust and the ports come from the test.
 */
#include <stdint.h>
#include <string.h>

#define __z88dk_fastcall
#define __z88dk_callee

/* The test calls the functions that a file keeps to itself. */
#define static

#include "game/state.c"
#include "flight/flight_state.c"
#include "flight/maths.c"
#undef HIGH
#include "flight/move.c"
#include "flight/ships.c"
#include "flight/think.c"
#include "flight/ships_pass.c"
#include "flight/ours.c"
#include "flight/talk.c"
#include "flight/jump.c"
#include "flight/pass.c"
#include "flight/controls.c"

uint8_t original[0x10000];
uint8_t randoms[4096];
int randoms_given, randoms_used;
uint8_t dusts[2];
int dust_at;
uint8_t ports[0x10000];
uint8_t dust, dust_turn;
uint16_t rnd_seed;
uint8_t rnd_carry;

uint8_t rnd(void)
{
    uint8_t r = randoms_used < randoms_given ? randoms[randoms_used] : 0;

    ++randoms_used;
    return r;
}

void dust_next(void)
{
    dust = dusts[dust_at & 1];
    ++dust_at;
}

uint8_t port_read(uint16_t port)
{
    return ports[port];
}

uint8_t orig_byte(uint16_t a)
{
    return original[a];
}

uint16_t orig_word(uint16_t a)
{
    return original[a] | (uint16_t)(original[a + 1] << 8);
}

/* After the test wrote ships[]: each knows its record. */
void heads_find(void)
{
    int i, n;

    for (i = 0; i < SLOTS; ++i)
        for (n = 0; n < TYPES; ++n)
            if (orig_word(0x6181 + 4 * n) == ships[i].shape)
                head_of[i] = heads + n;
}

#define V(n) { #n, &n, sizeof(n) }
#pragma pack(push, 8)
struct entry { const char *name; void *at; int size; };
#pragma pack(pop)
struct entry table[] = {
    V(ships), V(sun), V(planet), V(cmdr), V(view), V(danger), V(witch), V(dead),
    V(rate_roll), V(rate_pitch), V(rate_speed), V(my_roll), V(my_pitch), V(my_speed),
    V(shield_front), V(shield_rear), V(bank), V(laser_heat), V(cabin_heat), V(altitude),
    V(missile_state), V(missile_target), V(ecm_time), V(near_station), V(near_sun),
    V(near_planet), V(scooping), V(docker_on), V(compass), V(in_sights), V(firing),
    V(cloaked), V(pass_count), V(keys), V(key_char), V(options), V(sounds), V(messages),
    V(message_time), V(message_col), V(message_text), V(message_name), V(message_number),
    V(countdown), V(jump_kind), V(chosen), V(here_name), V(fuel_price), V(asks),
    V(title_type), V(dock_refused), V(cloak), V(nova_on), V(nova_radius),
    V(danger_light), V(flash), V(dust), V(dust_turn), V(last_top), V(thinkers), V(angry),
    V(blocked), V(bombing), V(at_dock), V(strain), V(fired), V(tag), V(beat), V(warned),
    V(other_ways), V(pod_time), V(dock_blocked), V(tunnel_due), V(cloak_beat), V(scene), V(warped),
    V(hurt_front), V(hurt_rear), V(original), V(randoms), V(randoms_given), V(randoms_used), V(dusts), V(dust_at),
    V(ports), { 0, 0, 0 }
};
