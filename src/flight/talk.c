/* The messages at the bottom of the view, the countdown and the colour of
 * danger. This says which message shows; the screens print it. */
#include "flight/inner.h"

static uint8_t beat;            /* the news and the warnings take turns */
static uint8_t warned;          /* turns until the next warning */

void talk_clear(void)
{
    uint8_t i;

    for (i = 0; i < 9; ++i)
        messages[i][0] &= 0x7F;
    message_text = 0;
}

void talk_show(uint8_t col, uint8_t text)
{
    message_time = 14;
    message_col = col;
    message_text = text;
}

void fuel_set(uint8_t n)
{
    cmdr.fuel = n < 70 ? n : 70;
}

void fuel_lose(void)
{
    if (!cmdr.fuel)
        return;
    say(SAY_FUEL);
    cmdr.fuel = 0;
}

static void warn(void)
{
    if (bank[3] < 0x9F) {
        cloak = 0;
        flash = 7;
        talk_show(10, 0x64);
        return;
    }
    if (scooping) {
        if (!cmdr.scoops)
            return;
        fuel_set(cmdr.fuel + 1);
        talk_show(8, 0xA0);
        return;
    }
    if (docker_on) {
        talk_show(5, 0x7B);
        return;
    }
    if (warned) {
        --warned;
        return;
    }
    warned = 70;
    if (cmdr.mission == 1)
        talk_show(3, 0x0F);
    else if (cmdr.nova && !nova_on)
        talk_show(2, 0xC2);
}

/* The panel shows the danger of the pass before. It is green again after
 * that, until something is near. */
static void danger_pass(void)
{
    if (!danger)
        return;
    danger_light = danger;
    if ((!shield_front || !shield_rear) && danger != DANGER_FLASH)
        danger_light = DANGER_RED;
    danger = DANGER_GREEN;
}

/* 1 when the countdown is over. */
uint8_t count_down(void)
{
    return countdown && !--countdown;
}

void talk_pass(void)
{
    uint8_t i;

    danger_pass();
    if (message_time) {
        --message_time;
        return;
    }
    if (++beat & 1) {
        warn();
        return;
    }
    for (i = 0; i < 9; ++i)
        if (messages[i][0] & 0x80) {
            messages[i][0] &= 0x7F;
            asks |= ASK_BEEP;
            talk_show(messages[i][0], messages[i][1]);
            return;
        }
}
