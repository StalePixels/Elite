/* The file of a commander on the SD card. title.h has the calls.
 *
 * The file calls need the ROM in MMU 0 and 1 and the system variables in MMU
 * 2. The interrupts are off during them. */
#include <errno.h>
#include <stdint.h>
#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "title/title.h"

static uint8_t old[4];
static uint8_t irq_state;

static void card_open(void)
{
    uint8_t n;

    irq_state = sp_irq_save();
    for (n = 0; n < 4; ++n)
        old[n] = sp_mmu_slot_get(n);
    sp_mmu_slot_map(0, 0xFF);
    sp_mmu_slot_map(1, 0xFF);
    sp_mmu_slot_map(2, 10);
    sp_mmu_slot_map(3, 11);
    errno = 0;
}

static void card_close(void)
{
    uint8_t n;

    for (n = 0; n < 4; ++n)
        sp_mmu_slot_map(n, old[n]);
    sp_irq_restore(irq_state);
}

#define TEMPORARY "ELITE.TMP"

/* WORKAROUND(z88dk #3217): the plain form is an array. The assembler warns
 * about the high byte of the address of an array in a bank. */
static char name_body[FILE_NAME_MOST];
static char *file_name = name_body;
static uint8_t entry[128];      /* attribute, name, 0, then time and size */

/* Does a name end in .ELI, in any case? Copies it to file_name if so. */
static uint8_t is_commander(const char *s)
{
    static const char end[] = ".ELI";
    uint8_t n, i;

    for (n = 0; s[n]; ++n) {
        if (n == FILE_NAME_MOST - 1)
            return 0;
        file_name[n] = s[n];
    }
    file_name[n] = 0;
    if (n < 5)
        return 0;
    for (i = 0; i < 4; ++i) {
        if ((s[n - 4 + i] & (i ? 0xDF : 0xFF)) != end[i])
            return 0;
    }
    return 1;
}

/* The first commander in the folder. */
static uint8_t card_first(void)
{
    uint8_t folder, r = 0;

    folder = esx_f_opendir(".");
    if (errno)
        return 0;
    while (!r && esx_f_readdir(folder, entry) == 1)
        r = !(entry[0] & ESX_DIR_A_DIR) && is_commander((const char *)entry + 1);
    esx_f_close(folder);
    errno = 0;
    return r;
}

static uint8_t record_read(void)
{
    uint8_t h, r;

    h = esx_f_open(file_name, ESX_MODE_R | ESX_MODE_OPEN_EXIST);
    if (errno)
        return FILE_MISSING;
    /* One byte more than there may be. */
    r = esx_f_read(h, record, RECORD_LENGTH) == RECORD_LENGTH &&
        esx_f_read(h, entry, 1) == 0;
    esx_f_close(h);
    return r && record_right() ? FILE_DONE : FILE_BAD;
}

uint8_t card_load(const char *name)
{
    uint8_t r = FILE_MISSING;

    card_open();
    if (*name) {
        file_name_make(file_name, name);
        r = record_read();
    } else if (card_first())
        r = record_read();
    card_close();
    return r;
}

/* The file is whole before it takes the place of an older one. */
uint8_t card_save(const char *name)
{
    uint8_t h, r;

    file_name_make(file_name, name);
    card_open();
    h = esx_f_open(TEMPORARY, ESX_MODE_W | ESX_MODE_OPEN_CREAT_TRUNC);
    r = FILE_BAD;
    if (!errno) {
        if (esx_f_write(h, record, RECORD_LENGTH) == RECORD_LENGTH && !errno)
            r = FILE_DONE;
        esx_f_close(h);
        if (errno)
            r = FILE_BAD;
        if (r == FILE_DONE) {
            esx_f_unlink(file_name);
            errno = 0;
            esx_f_rename(TEMPORARY, file_name);
            if (errno)
                r = FILE_BAD;
        } else
            esx_f_unlink(TEMPORARY);
    }
    card_close();
    return r;
}
