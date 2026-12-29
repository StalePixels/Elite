/* Inside the title. */
#ifndef TITLE_H
#define TITLE_H

#include <stdint.h>

/* The file of a commander, in the folder of the NEX: its name, then .ELI. A
 * name of 9 or 10 characters goes on in the extension, after a C. */
#define FILE_NAME_MOST 13
void file_name_make(char *to, const char *name);

/* The record: 4 bytes that say what it is, the commander, and a check value. */
#define RECORD_LENGTH (4 + 0x66 + 2)
extern uint8_t record[RECORD_LENGTH];
void record_make(void);         /* from cmdr */
uint8_t record_right(void);     /* 1: the check value fits */

#define FILE_DONE 0
#define FILE_MISSING 1
#define FILE_BAD 2
/* card.c. With an empty name, load takes the first commander in the folder. */
uint8_t card_load(const char *name);
uint8_t card_save(const char *name);

/* The two numbers for a competition (0xD386). */
void competition_make(uint16_t *first, uint16_t *second);

#endif
