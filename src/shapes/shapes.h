/* The ships in the view's own form, in SHAPES_PAGE from its start. The page is
 * linked and called on its own: sp_far8(shapes_make, SHAPES_CODE_PAGE). */
#ifndef SHAPES_H
#define SHAPES_H

#include <stdint.h>

/* The start of the page, by type, from 1. Addresses are those at 0x0000. */
typedef struct {
    uint16_t at[20];            /* its shape_t */
    uint16_t from[20];          /* the ship in the original */
    uint8_t top[20];            /* highest speed */
} shape_list_t;
#define LIST ((shape_list_t *)0)

/* geom.asm has the format of what follows it. */
typedef struct {
    uint8_t vertices, all, faces, extras;
    uint16_t vertices_at, faces_at, extras_at;
    uint16_t radius;            /* of a ball around all corners */
    uint8_t scale;              /* the corners are halved this many times */
    uint8_t dot;                /* from this high byte of z on it is a dot */
    uint8_t gun;                /* vertex */
    uint8_t dot_colour;
} shape_t;

void *shapes_make(void);

#endif
