/* The state of the flight bank that must be in main memory. Other parts read
 * most of it: flight.h. */
#include "flight/inner.h"

head_t *head_of[SLOTS];
uint16_t way[3];

uint8_t asks;
uint8_t title_type;
uint8_t dock_refused;
uint8_t cloak;
uint8_t nova_on, nova_radius;
uint8_t danger_light;
uint8_t flash;
