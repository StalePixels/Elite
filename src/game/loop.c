/* The game from the title to its end.
 *
 * In a space view, each turn of the loop runs the passes of the rules that are
 * due, draws one picture in the hidden buffer and shows it. On a screen of
 * text in flight, the passes go on behind it. In the station nothing moves.
 */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "spooge.h"
#include "flight/flight.h"
#include "game/clock.h"
#include "game/loop.h"
#include "game/pages.h"
#include "game/parts.h"
#include "game/state.h"
#include "game/video.h"

#define FLIGHT(f) sp_far16(f, SP_BANK16(FLIGHT_BANK))
#define VIEW(f) sp_far16(f, SP_BANK16(VIEW_BANK))
#define PANEL(f) sp_far16(f, SP_BANK16(PANEL_BANK))
#define SCREENS(f) sp_far16(f, SP_BANK16(SCREENS_BANK))
#define TITLE(f) sp_far16(f, SP_BANK16(TITLE_BANK))
#define RESULT(f) (uint8_t)(uint16_t)(f)

/* The most passes for one picture. A longer stop slows the game. */
#define PASSES_MOST 3

#define TUNNEL_STATION 0
#define TUNNEL_JUMP 1
/* The original's times, in 1/50 s: its tunnels and the long sounds before or
 * after them. Here the sound plays in the tunnel. */
#define LAUNCH_STEPS 267
#define DOCK_STEPS 217
#define DOCK_SOUND_AT (DOCK_STEPS - 51)
#define JUMP_STEPS 292
#define DEATH_WAIT 50

#define LONG_STATION 0
#define LONG_ARRIVE 1
#define LONG_JUMP 2
#define LONG_DEATH 3

#define SCREEN_STATUS 11
#define TEXT_OVER 9
#define TEXT_REFUSED 0x0D
#define TEXT_ATTACKED 0xD4

#define KEY_FILES 0x20          /* of keys[1] */
#define KEY_PAUSE 0x80          /* of keys[2] */
#define KEYS_JUMP 0x30          /* of keys[2] */

/* Where the game goes on. */
#define TO_TITLE 0
#define TO_SECOND 1             /* the second screen of the title */
#define TO_STATION 2
#define TO_SPACE 3

uint8_t game_waits;             /* 1 from the first title on, for the tests */
static uint8_t space_shows;     /* Layer 2 has the view and the panel */

/* Shows the picture, one in a frame at most. The interrupt is below the picture,
 * so flip does not wait after it. */
static void picture_show(void)
{
    static uint8_t last;

    while (clock_frames == last)
        ;
    flip();
    last = clock_frames;
}

static void keys_clear(void)
{
    uint8_t n;

    for (n = 0; n != 5; ++n)
        keys[n] = 0;
}

static void space_open(void)
{
    if (space_shows)
        return;
    space_shows = 1;
    SCREENS(screen_clear);
    video_black();
    VIEW(view_reset);
    PANEL(panel_enter);
    PANEL(panel_sprites);
}

static void space_close(void)
{
    if (!space_shows)
        return;
    space_shows = 0;
    PANEL(panel_leave);
}

static void screen_show(uint8_t n)
{
    space_close();
    view = n;
    SCREENS(screen_open);
}

/* A tunnel goes on for its time, with its long sound from step sound_at. */
static void tunnel(uint8_t kind, uint8_t sound, uint16_t sound_at, uint16_t steps)
{
    uint16_t start;
    uint8_t silent = 1;

    clock_flies = 0;
    space_open();
    PANEL(panel_leave);
    SCREENS(screen_clear);
    ring_kind = kind;
    start = clock_now();
    for (;;) {
        ring_time = clock_now() - start;
        if (ring_time >= steps)
            break;
        if (silent && ring_time >= sound_at) {
            silent = 0;
            sound_long(sound);
        }
        VIEW(view_ring_draw);
        PANEL(panel_draw);
        picture_show();
    }
    VIEW(view_reset);
    PANEL(panel_enter);
    clock_restart();
}

/* The keys for views and screens (0x8E95). */
static void view_keys(void)
{
    uint8_t k = keys[2] & 0x0F, n = 0;

    if (k) {
        for (; !(k & 1); k >>= 1)
            ++n;
        keys[2] &= 0xF0;
        keys[0] &= 0xC0;
        if (danger == DANGER_DOCKED) {
            if (n)
                screen_show(n + 3);
            else
                asks |= ASK_LAUNCH;
            return;
        }
        view = jump_kind ? VIEW_FRONT : n;
        return;
    }
    k = keys[0] & 0x3F;
    if (!k)
        return;
    for (n = 7; !(k & 0x20); k <<= 1)
        ++n;
    keys[0] &= 0xC0;
    if (n != view)
        screen_show(n);
}

/* --- in space ---------------------------------------------------------------*/

static void jump(void)
{
    FLIGHT(flight_jump);
    if (asks & ASK_FIND)
        SCREENS(galaxy_find);
    FLIGHT(flight_arrive);
    if (!witch)
        SCREENS(galaxy_market);
    asks &= ~(ASK_JUMP | ASK_FIND);
    tunnel(TUNNEL_JUMP, LONG_JUMP, 0, JUMP_STEPS);
    sound_long(LONG_ARRIVE);
}

/* One pass of the rules, and what it asks for. */
static void pass(void)
{
    uint8_t was_locked = missile_state;

    if (FLIGHT_FIND)
        SCREENS(galaxy_find);
    FLIGHT(flight_pass);
    if (asks & ASK_JUMP)
        jump();
    if (asks & ASK_BEEP) {
        asks &= ~ASK_BEEP;
        if (missile_state == 2 && was_locked != 2)
            sound_lock();
        else
            sound_beep();
    }
    if (asks & ASK_DEATH) {
        asks &= ~ASK_DEATH;
        space_open();
        sound_long(LONG_DEATH);
        SCREENS(screen_clear);
        text_number = TEXT_OVER;
        text_col = 10;
        text_row = 7;
        SCREENS(screen_text);
    }
    if (asks & ASK_WARP)
        asks &= ~ASK_WARP;
    if (flash) {
        video_flash(flash);
        flash = 0;
    }
    if (view <= VIEW_RIGHT && !dead)
        SCREENS(screen_flight_text);
}

static uint8_t in_space(void)
{
    uint8_t n;

    space_open();
    clock_restart();
    for (;;) {
        for (n = 0; n != PASSES_MOST && clock_pass_due(); ++n) {
            pass();
            if (asks & ASK_OVER) {
                for (n = DEATH_WAIT; n; --n)
                    frame_wait();
                return TO_TITLE;
            }
            if (asks & ASK_DOCK)
                return TO_STATION;
        }
        if (n == PASSES_MOST)
            clock_restart();
        if (!dead) {
            view_keys();
            if (keys[2] & KEY_PAUSE) {
                sound_stop();
                TITLE(title_pause);
                clock_restart();
                if (title_again)
                    return TO_TITLE;
            }
        }
        if (view > VIEW_RIGHT) {
            SCREENS(screen_step);
            frame_wait();
            continue;
        }
        space_open();
        VIEW(view_draw);
        PANEL(panel_draw);
        picture_show();
        PANEL(panel_sprites);
        video_flash_step();
    }
}

/* --- in the station -----------------------------------------------------------*/

static uint8_t dock(void)
{
    uint8_t n;

    asks = 0;
    view = VIEW_FRONT;
    tunnel(TUNNEL_STATION, LONG_STATION, DOCK_SOUND_AT, DOCK_STEPS);
    clock_flies = 0;
    FLIGHT(flight_dock);
    space_close();
    n = cmdr.mission;
    if (n == 1 || n == 2)
        SCREENS(screen_offer);
    else if (n == 5)
        SCREENS(screen_won);
    /* A lawless station can turn us away after an offer, too. */
    if (n == 4 || dock_refused) {
        text_number = n == 4 ? TEXT_ATTACKED : TEXT_REFUSED;
        SCREENS(screen_end);
        return TO_TITLE;
    }
    return TO_STATION;
}

static uint8_t in_station(void)
{
    clock_flies = 0;
    keys_clear();
    screen_show(SCREEN_STATUS);
    for (;;) {
        frame_wait();
        view_keys();
        if (asks & ASK_LAUNCH) {
            asks = 0;
            return TO_SPACE;
        }
        if (keys[2] & KEY_PAUSE) {
            sound_stop();
            TITLE(title_pause);
            if (title_again)
                return TO_TITLE;
        }
        if (keys[2] & KEYS_JUMP) {
            keys[2] &= ~KEYS_JUMP;
            SCREENS(screen_docked_jump);
            screen_show(SCREEN_STATUS);
        }
        if (keys[1] & KEY_FILES) {
            keys_clear();
            sound_stop();
            if (RESULT(TITLE(title_file_menu)))
                return TO_SECOND;
            keys_clear();
            screen_show(SCREEN_STATUS);
        }
        SCREENS(screen_step);
    }
}

/* --- the title ------------------------------------------------------------------*/

static void title(uint8_t to)
{
    uint8_t r = TITLE_SCREEN;

    sound_stop();
    clock_flies = 0;
    space_close();
    FLIGHT(flight_new_game);
    SCREENS(galaxy_start);
    view = VIEW_FRONT;
    if (to == TO_SECOND)
        TITLE(title_open_second);
    else
        TITLE(title_open);
    game_waits = 1;
    for (;;) {
        if (r == TITLE_SCREEN) {
            video_black();
            VIEW(view_reset);
        }
        if (r != TITLE_GOES) {
            FLIGHT(flight_title_ship);
            clock_restart();
        }
        while (clock_pass_due())
            FLIGHT(flight_title_turn);
        VIEW(view_title_draw);
        picture_show();
        r = RESULT(TITLE(title_step));
        if (r == TITLE_START)
            break;
    }
    clock_flies = 0;
    ships[SLOT_OWN].energy = 0;
    /* The commander that the title left: the first one, or one from a file. */
    FLIGHT(flight_new_game);
    SCREENS(galaxy_start);
}

void game_run(void)
{
    uint8_t to = TO_TITLE;

    for (;;) {
        if (to < TO_STATION)
            title(to);
        to = in_station();
        while (to == TO_SPACE) {
            FLIGHT(flight_launch);
            tunnel(TUNNEL_STATION, LONG_STATION, 0, LAUNCH_STEPS);
            to = in_space();
            if (to == TO_STATION) {
                to = dock();
                if (to == TO_STATION)
                    to = in_station();
            }
        }
    }
}
