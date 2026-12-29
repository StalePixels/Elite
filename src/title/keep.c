/* The commander that a new game starts with, at 0xA910 of the original: the
 * one from the tape, until one is loaded or saved. Main memory. */
#include <stdint.h>

#include "mem/mem.h"
#include "game/pages.h"
#include "game/parts.h"
#include "game/state.h"
#include "title/keep.h"

#define FIRST_COMMANDER 0xA910

uint8_t title_again;

void commander_keep(void)
{
    const uint8_t *from = (const uint8_t *)&cmdr;
    uint8_t old = sp_mmu_slot_get(7), n;
    uint8_t *to = (uint8_t *)0xE000 + ORIG_OFFSET(FIRST_COMMANDER);

    /* All of it is in one page. */
    sp_mmu_slot_map(7, ORIG_PAGE_OF(FIRST_COMMANDER));
    for (n = sizeof cmdr; n; --n)
        *to++ = *from++;
    sp_mmu_slot_map(7, old);
}
