/* The rules in flight on the Next, for test/flight/next.sh: the flight of
 * script.h, with a mark for the probe before and after each pass. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "spooge.h"
#include "disk/disk.h"
#include "game/pages.h"
#include "game/parts.h"

volatile uint8_t mark;

#define FLIGHT(f) sp_far16(f, SP_BANK16(FLIGHT_BANK))
#define script_mark(n) (mark = (n))

#include "flight_script.h"         /* next.sh copies test/flight/script.h here */

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_PANEL);
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    script_run();
    for (;;)
        ;
}
