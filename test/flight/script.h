/* A flight that is the same on every machine: the Next's build and this
 * computer's must have the same state after each pass. Both programs include
 * this. FLIGHT(f) calls a function of the flight bank. script_mark(n) tells the
 * test: 1 a pass begins, 2 it ended, 3 the state has its sum in `script_sum`,
 * 4 all done.
 */
#include <stdint.h>
#include <string.h>

#include "game/orig.h"
#include "game/parts.h"
#include "game/rnd.h"
#include "game/state.h"
#include "flight/flight.h"

void *thargoids(void);
void *visitors(void);

#define SCRIPT_PASSES 1600

volatile uint16_t script_sum;
uint8_t script_ships;           /* in this pass, without the station */
static uint16_t script_seed;

static uint8_t chance(void)
{
    script_seed ^= script_seed << 7;
    script_seed ^= script_seed >> 9;
    script_seed ^= script_seed << 8;
    return (uint8_t)(script_seed >> 4);
}

static void add(const void *from, uint8_t n)
{
    const uint8_t *p = from;
    uint16_t s = script_sum;

    while (n--)
        s = ((s << 1) | (s >> 15)) + *p++;
    script_sum = s;
}

static void sum_state(void)
{
    uint8_t n;

    script_sum = 0;
    for (n = 0; n < SLOTS; ++n)
        if (ships[n].energy)
            add(ships + n, sizeof(ship_t));
    add(sun, 9);
    add(planet, 9);
    add(&cmdr, sizeof(cmdr));
    add(&view, 1);
    add(&danger, 1);
    add(&rate_speed, 2);
    add(&shield_front, 1);
    add(&shield_rear, 1);
    add(bank, 4);
    add(&laser_heat, 1);
    add(&cabin_heat, 1);
    add(&altitude, 1);
    add(&missile_state, 1);
    add(&ecm_time, 1);
    add(&near_station, 1);
    add(&near_planet, 1);
    add(compass, 3);
    add(&in_sights, 1);
    add(&sounds, 1);
    add(&message_time, 1);
    add(&message_text, 1);
    add(&countdown, 1);
    add(&rnd_seed, 2);
    add(&dead, 1);
    add(&asks, 1);
}

/* 0 to 6 ships near us, that think and mean it. */
static void company(uint8_t n)
{
    uint8_t i;

    for (i = 1; i < SLOTS; ++i)
        ships[i].energy = 0;
    cmdr.mission = 0;
    while (n) {
        for (i = 1; i < 7 && ships[i].energy; ++i)
            ;
        if (chance() & 1)
            FLIGHT(visitors);
        else
            FLIGHT(thargoids);
        for (; i < 7 && ships[i].energy; ++i) {
            if (!n) {
                ships[i].energy = 0;
                continue;
            }
            --n;
            ships[i].pos[0].lo = (uint16_t)(chance() & 7) << 8 | chance();
            ships[i].pos[1].lo = (uint16_t)(chance() & 7) << 8 | chance();
            ships[i].pos[2].lo = (uint16_t)(chance() & 15) << 8 | chance();
            ships[i].pos[2].hi = chance() & 0x80;
        }
    }
}

static void all_well(void)
{
    uint8_t i;

    shield_front = shield_rear = 0xA0;
    for (i = 0; i < 4; ++i)
        bank[i] = 0xA0;
}

static void begin(uint16_t seed)
{
    script_seed = seed;
    FLIGHT(flight_new_game);
    rnd_seed = seed ^ 0x3C5A;
    FLIGHT(flight_launch);
    cmdr.missiles = 4;
    cmdr.laser[0] = cmdr.laser[1] = cmdr.laser[2] = cmdr.laser[3] = 1 + (chance() & 3);
    cmdr.ecm = cmdr.scoops = 1;
}

static void script_run(void)
{
    uint16_t n;
    uint8_t i, k;

    controls_setup();
    begin(0x1234);
    for (n = 0; n < SCRIPT_PASSES; ++n) {
        k = (uint8_t)n & 63;
        if (!k) {
            company((uint8_t)(n >> 6) % 7);
            view = chance() & 3;
        }
        if ((chance() & 7) == 0)
            keys[3] |= 1 << (chance() & 3);
        if ((chance() & 63) == 0)
            keys[3] |= 0x10;
        rate_roll = (uint16_t)(chance() & 0x8F) << 8;
        rate_pitch = (uint16_t)(chance() & 0x8F) << 8;
        rate_speed = (uint16_t)(chance() & 0x1F) << 8;
        if (n == 700 || n == 1100) {
            chosen.distance = 20;
            chosen.seed[0] = 0x5A4A + n;
            chosen.seed[1] = 0x0248 * n;
            chosen.seed[2] = 0xB753;
            chosen.economy = 3;
            chosen.government = 5;
            chosen.x = chosen.y = (uint8_t)n;
            cmdr.fuel = 70;
            keys[2] |= 0x10;
        }
        if (n < 1500)
            all_well();
        asks = sounds = 0;
        script_ships = 0;
        for (i = 1; i < SLOTS; ++i)
            if (ships[i].energy)
                ++script_ships;
        script_mark(1);
        FLIGHT(flight_pass);
        script_mark(2);
        if (asks & ASK_JUMP) {
            FLIGHT(flight_jump);
            FLIGHT(flight_arrive);
        }
        if (asks & ASK_DOCK) {
            FLIGHT(flight_dock);
            FLIGHT(flight_launch);
        }
        sum_state();
        script_mark(3);
        if (asks & ASK_DEATH)
            begin(n);
    }
    script_mark(4);
}
