/* What is in the file of a commander, and the numbers for a competition. Title.h
 * has the calls. */
#include <stdint.h>
#include <string.h>

#include "game/state.h"
#include "title/title.h"

static const uint8_t sign[4] = { 'E', 'L', 'I', 1 };    /* and the version */

uint8_t record[RECORD_LENGTH];

void file_name_make(char *to, const char *name)
{
    uint8_t n;

    for (n = 0; n < 8 && *name; ++n)
        *to++ = *name++;
    *to++ = '.';
    if (*name) {
        *to++ = 'C';
        while (*name)
            *to++ = *name++;
    } else {
        *to++ = 'E';
        *to++ = 'L';
        *to++ = 'I';
    }
    *to = 0;
}

/* Fletcher's sum, so that two bytes in the wrong order do not fit. */
static uint16_t check(void)
{
    uint8_t a = 0x5A, b = 0, n;

    for (n = 0; n < RECORD_LENGTH - 2; ++n) {
        a += record[n];
        b += a;
    }
    return (uint16_t)b << 8 | a;
}

void record_make(void)
{
    uint16_t sum;

    memcpy(record, sign, 4);
    memcpy(record + 4, &cmdr, sizeof cmdr);
    sum = check();
    record[RECORD_LENGTH - 2] = (uint8_t)sum;
    record[RECORD_LENGTH - 1] = (uint8_t)(sum >> 8);
}

uint8_t record_right(void)
{
    uint16_t sum = check();

    return !memcmp(record, sign, 4) && record[RECORD_LENGTH - 2] == (uint8_t)sum &&
           record[RECORD_LENGTH - 1] == (uint8_t)(sum >> 8);
}

/* 1 when n has an odd number of bits. */
static uint8_t odd(uint8_t n)
{
    n ^= n >> 4;
    n ^= n >> 2;
    n ^= n >> 1;
    return n & 1;
}

void competition_make(uint16_t *first, uint16_t *second)
{
    uint8_t rank = cmdr.kills[2] << 1 | cmdr.kills[1] >> 7;
    uint8_t high = (uint8_t)(cmdr.cash_high >> 8), low = (uint8_t)cmdr.cash_high;
    uint8_t a = cmdr.galaxy;

    if (cmdr.missions & 0x08)
        a |= 0x08;
    if (cmdr.missions & 0x40)
        a |= 0x10;
    a = a << 3 | a >> 5;
    a = a >> 1 | odd(rank) << 7;
    a = a >> 1 | odd(high) << 7;
    a = a >> 1 | odd(low) << 7;
    a = (a ^ low) + 0x3D;
    rank = (rank ^ a) + 0x66;
    high = (high ^ rank) + 0x8F;
    low = (low ^ high) + 0xC7;
    *first = (uint16_t)high << 8 | low;
    *second = (uint16_t)a << 8 | rank;
}
