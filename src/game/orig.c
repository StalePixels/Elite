/* The original's data. orig.h has the calls. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "game/orig.h"
#include "game/pages.h"

uint8_t orig_byte(uint16_t address) __z88dk_fastcall
{
    uint8_t old = sp_mmu_slot_get(7), v;

    address -= ORIG_FIRST;
    sp_mmu_slot_map(7, ORIG_PAGE + (uint8_t)(address >> 13));
    v = *(SP_PTR(0xE000) + (address & 0x1FFF));
    sp_mmu_slot_map(7, old);
    return v;
}

uint16_t orig_word(uint16_t address) __z88dk_fastcall
{
    uint8_t low = orig_byte(address);

    return low | ((uint16_t)orig_byte(address + 1) << 8);
}

void orig_copy(void *to, uint16_t address, uint16_t n)
{
    uint8_t old = sp_mmu_slot_get(7), page;
    uint8_t *d = to;
    uint16_t part;

    address -= ORIG_FIRST;
    page = ORIG_PAGE + (uint8_t)(address >> 13);
    address &= 0x1FFF;
    while (n) {
        part = 0x2000 - address;
        if (part > n)
            part = n;
        sp_mmu_slot_map(7, page++);
        memcpy(d, SP_PTR(0xE000) + address, part);
        d += part;
        n -= part;
        address = 0;
    }
    sp_mmu_slot_map(7, old);
}
