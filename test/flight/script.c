/* The flight of script.h on this computer: the sum after each pass. */
#include <stdio.h>
#include <stdint.h>

#define __z88dk_fastcall
#define __z88dk_callee
#define FLIGHT(f) f()

static void script_mark(uint8_t n);

#include "script.h"

static uint8_t original[0x10000];

static void script_mark(uint8_t n)
{
    if (n == 3)
        printf("%d %u\n", script_ships, script_sum);
}

uint8_t orig_byte(uint16_t a)
{
    return original[a];
}

uint16_t orig_word(uint16_t a)
{
    return original[a] | (uint16_t)(original[a + 1] << 8);
}

uint8_t port_read(uint16_t p)
{
    (void)p;
    return 0xFF;
}

int main(int n, char **v)
{
    FILE *f = n > 1 ? fopen(v[1], "rb") : 0;

    if (!f || fseek(f, 7109, SEEK_SET) || fread(original + 0x6048, 40801, 1, f) != 1)
        return 1;
    fclose(f);
    script_run();
    return 0;
}
