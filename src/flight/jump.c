/* Between systems: the jump keys, the jump, the arrival, and the missions
 * that begin with a jump. */
#include <string.h>

#include "flight/inner.h"

uint8_t dock_blocked;
uint8_t tunnel_due;
static uint8_t text_behind;     /* the jump came on a screen of text */

/* H, and for the next galaxy the other key with it. `chosen` is the system at
 * the cursor. */
void jump_keys(void)
{
    uint8_t k = keys[2] & 0x30;

    if (!k)
        return;
    keys[2] &= ~0x30;
    /* A fault of the original: after this key, the station does not let us in
     * before the next jump. */
    dock_blocked = 1;
    if (countdown)
        return;
    if (k == 0x20)
        return;
    if (k == 0x30) {
        if (!cmdr.drive)
            return;
        jump_kind = 2;
        countdown = 21;
        talk_show(6, 0x74);
        message_time = 21;
        asks |= ASK_BEEP;
        return;
    }
    if (!chosen.distance)
        return;
    asks |= ASK_BEEP;
    if (chosen.distance > cmdr.fuel) {
        talk_show(6, 0xC1);
        return;
    }
    jump_kind = 1;
    countdown = 21;
    talk_show(5, 0xC0);
    message_time = 21;
}

static void next_galaxy(void)
{
    uint8_t i;

    cmdr.mission = 0;
    cmdr.nova = 0;
    nova_on = 0;
    cmdr.drive = 0;
    fuel_price = cmdr.galaxy + 1;
    cmdr.galaxy = fuel_price & 7;
    for (i = 0; i < 6; ++i)
        cmdr.seeds[i] = (uint8_t)(cmdr.seeds[i] << 1) | (cmdr.seeds[i] >> 7);
    cmdr.legal = 0;
    asks |= ASK_FIND;
}

void *flight_jump(void)
{
    uint8_t left;

    text_behind = view > VIEW_RIGHT;
    witch = 0;
    talk_clear();
    if (jump_kind == 2 || cmdr.nova) {
        next_galaxy();
        return 0;
    }
    /* A fault of the original: fuel lost in the countdown comes back, because
     * less than 0 is more than 70 here. */
    left = cmdr.fuel - (uint8_t)chosen.distance;
    fuel_set(left);
    fuel_price = (uint8_t)(chosen.economy << 1) + (70 - left);
    cmdr.legal >>= 1;
    if ((options & OPTION_WITCH) || dust == 0xF9)
        witch = 1;
    return 0;
}

static void lost(void)
{
    chosen.x = (uint8_t)(((uint16_t)chosen.x + cmdr.here[3]) >> 1);
    chosen.y = (uint8_t)(((uint16_t)chosen.y + cmdr.here[1]) >> 1);
    cmdr.here[3] = chosen.x;
    cmdr.here[1] = chosen.y;
    near_planet = 0;
    here_name[0] = 0;
    chosen.name[0] = 0;
}

/* Sun, planet and station get their places from the seeds. */
static void system_make(void)
{
    uint8_t a, b, c, d, e;
    ship_t *s = ships + SLOT_STATION;
    uint8_t *to;

    e = cmdr.here[0];
    d = cmdr.here[1];
    c = cmdr.here[2];
    b = cmdr.here[3];
    memset(sun, 0, sizeof(sun));
    memset(planet, 0, sizeof(planet));
    near_station = 0;
    sun[0].hi = (cmdr.here[5] & 0x83) | 1;
    sun[1].hi = (cmdr.here[4] & 0x83) | 1;
    sun[2].hi = (((b | c) & 7) + 4) | 0x81;
    planet[0].hi = (e & 0x83) | 1;
    planet[1].hi = (c & 0x83) | 1;
    planet[2].hi = ((d | e) & 7) + 3;

    /* The station is a step beside the planet, or before or behind it. */
    memcpy(s->pos, planet, sizeof(planet));
    a = cmdr.here[4];
    to = (uint8_t *)(a & 1 ? s->pos + 2 : s->pos);
    to[1] |= 0x80;
    d = to[2] & 0x80;
    b = to[2] & 0x7F;
    if (a & 2)
        ++b;
    else if (b == 1) {
        b = 0;
        d ^= 0x80;
    } else
        b -= 2;
    to[2] = d | (b & 0x7F);

    /* It looks at the planet, or away. */
    memset(s->nose, 0, 18);
    HI(s->roof[1]) = 0x7F;
    if (!(a & 1)) {
        if (s->pos[0].hi < planet[0].hi) {
            HI(s->nose[0]) = 0x7F;
            HI(s->side[2]) = 0xFF;
        } else {
            HI(s->nose[0]) = 0xFF;
            HI(s->side[2]) = 0x7F;
        }
    } else
        HI(s->nose[2]) = HI(s->side[0]) = s->pos[2].hi < planet[2].hi ? 0x7F : 0xFF;
}

/* Missions 1 and 3 go on, and 1 to 3 begin. */
static void missions(void)
{
    ship_t *s = ships + SLOT_STATION;
    uint8_t low;

    if (!cmdr.galaxy)
        return;
    if (s->kind & KIND_LOST) {
        s->kind &= ~KIND_LOST;
        cmdr.mission = 5;
    } else if (cmdr.mission) {
        if (cmdr.mission == 1)
            cmdr.mission = 2;
        else if (cmdr.mission == 4)
            cmdr.mission = 3;
        if (!memcmp(cmdr.here, cmdr.seeds, 6))
            cmdr.mission = 4;
    }
    low = (uint8_t)++cmdr.jumps;
    if (!(cmdr.missions & 1)) {
        if (low >= 32) {
            cmdr.missions |= 1;
            cmdr.nova = 1;
            flash = 2;
            fuel_lose();
            return;
        }
    } else if (!(cmdr.missions & 2)) {
        if (low >= 128) {
            cmdr.missions |= 2;
            return;
        }
    } else if (!(cmdr.missions & 4)) {
        if (low >= 254) {
            cmdr.missions |= 4;
            cmdr.mission = 1;
            return;
        }
    }
    /* A lawless station can refuse us: it does not turn. */
    if ((uint8_t)(~cmdr.government & 7) >= dust)
        s->roll &= 0x7F;
}

void *flight_arrive(void)
{
    if (witch)
        lost();
    else {
        memcpy(cmdr.here, chosen.seed, 6);
        memcpy(here_name, chosen.name, sizeof(here_name));
        cmdr.tech = chosen.tech;
        cmdr.government = chosen.government;
        cmdr.market = dust;
        system_make();
        /* The cursor may have moved in the countdown. We are there then. */
        cmdr.here[3] = chosen.x;
        cmdr.here[1] = chosen.y;
        missions();
    }
    tunnel_due = 1;
    view = VIEW_FRONT;
    cabin_heat = scooping = missile_state = cloaked = dock_blocked = 0;
    altitude = 0xA0;
    talk_pass();
    if (text_behind)
        pass_last();
    else
        pass_end();
    return 0;
}
