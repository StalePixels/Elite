/* All pages above 23, in one place. An 8K page n holds half of 16K bank n / 2.
 *
 *  18-23  Layer 2 buffer A (banks 9 to 11), first with the loading screen
 *  24     page motion: places between two passes, for the view
 *  25-27  free
 *  28-29  the places of the files on the card (SPO/OGE)
 *  32-33  bank view: the picture of space
 *  34-35  bank flight: the rules in flight
 *  36-37  bank screens: texts, trade, charts, galaxy
 *  38-39  bank panel: dials, scanner, compass, sprites
 *  40-41  boot and disk (SPO/OGE)
 *  42     the index of the pictures (SPO/OGE)
 *  43     page shapes: makes the ships in 59, once
 *  44-45  bank title: title, save and load, pause
 *  46-47  free
 *  48-53  Layer 2 buffer B (banks 24 to 26)
 *  54-58  the original's code block, 0x6048 to 0xFFA8, as it is on the tape
 *  59     the ships in the view's own form, made at the start
 *  60     room for making them
 *  61-62  the picture of the panel (group panel)
 *  63     tables of the view, and what page motion gives it
 *  64     the sound's code for the copper's list, made at the start
 *  65-69  samples, made at the start
 */
#ifndef PAGES_H
#define PAGES_H

#define VIEW_BANK 16
#define FLIGHT_BANK 17
#define SCREENS_BANK 18
#define PANEL_BANK 19
#define TITLE_BANK 22

#define L2_BANK_A 9
#define L2_BANK_B 24
#define ORIG_PAGE 54
#define ORIG_FIRST 0x6048
#define ORIG_LENGTH 40801
#define SHAPES_PAGE 59
#define SHAPES_CODE_PAGE 43
#define MOTION_PAGE 24
#define PANEL_PAGE 61
#define VIEW_TABLES_PAGE 63
#define SOUND_PAGE 64

/* The page and the offset in it of an address of the original. */
#define ORIG_PAGE_OF(a) (ORIG_PAGE + (uint8_t)(((uint16_t)(a) - ORIG_FIRST) >> 13))
#define ORIG_OFFSET(a) (((uint16_t)(a) - ORIG_FIRST) & 0x1FFF)

#endif
