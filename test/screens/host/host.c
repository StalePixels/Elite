/* What the parts screens and title need, on this computer. A test puts the
 * original's memory in host_memory and the keys in host_keys. Every character
 * that is written goes to host_text. */
#include <setjmp.h>
#include <stdint.h>
#include <string.h>

#include "game/orig.h"
#include "game/parts.h"
#include "game/state.h"
#include "mem/mem.h"
#include "screens/draw.h"
#include "screens/keys.h"
#include "screens/say.h"
#include "title/title.h"

uint8_t host_memory[65536];
struct { uint8_t col, row, code, colour; } host_text[8192];
int host_texts;
uint8_t host_map[32][40][2];            /* the tilemap */
uint8_t host_keys[64];
int host_key_at, host_key_count;
uint8_t host_file[RECORD_LENGTH], host_file_there;
char host_file_name[FILE_NAME_MOST];
unsigned char host_port;
uint8_t hidden_bank, title_type, title_again;
uint8_t clip_top, clip_bottom;

static jmp_buf out;

/* Calls a function. Returns 0, or 1 when it wanted a key more than there is. */
int host_call(void *(*f)(void))
{
    if (setjmp(out))
        return 1;
    f();
    return 0;
}

/* One with a number and no result. */
int host_call_number(void (*f)(uint8_t), uint8_t n)
{
    if (setjmp(out))
        return 1;
    f(n);
    return 0;
}

uint8_t orig_byte(uint16_t a) { return host_memory[a]; }
uint16_t orig_word(uint16_t a) { return host_memory[a] | host_memory[(uint16_t)(a + 1)] << 8; }
void orig_copy(void *to, uint16_t a, uint16_t n) { (void)to; (void)a; (void)n; }
void commander_keep(void) { memcpy(host_memory + 0xA910, &cmdr, sizeof cmdr); }

void tile_write(uint8_t col, uint8_t row, uint8_t code, uint8_t colour)
{
    host_map[row][col][0] = code;
    host_map[row][col][1] = colour << 1;
    if (host_texts == 8192)
        return;
    host_text[host_texts].col = col - 4;
    host_text[host_texts].row = row - 4;
    host_text[host_texts].code = code;
    host_text[host_texts++].colour = colour;
}
void tile_fill(uint8_t col, uint8_t row, uint8_t w, uint8_t h, uint8_t code, uint8_t colour)
{
    uint8_t x, y;

    for (y = row; y < row + h; ++y) {
        for (x = col; x < col + w; ++x) {
            if (code != 0xFF)
                host_map[y][x][0] = code;
            host_map[y][x][1] = colour << 1;
        }
    }
}
void tile_colour(uint8_t col, uint8_t row, uint8_t w, uint8_t h, uint8_t colour)
{
    tile_fill(col, row, w, h, 0xFF, colour);
}

uint8_t key_wait(void)
{
    if (host_key_at == host_key_count)
        longjmp(out, 1);
    return host_keys[host_key_at++];
}
void steps_wait(uint8_t n) { (void)n; }
void keys_off(void) { }
void key_up_wait(void) { }
void frame_wait(void) { }
void flip(void) { }
void sound_beep(void) { }
void sound_chirp(void) { }

void back_draw(uint8_t style) { (void)style; }
void draw_box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t c) { (void)x, (void)y, (void)w, (void)h, (void)c; }
void panel(uint8_t row, uint8_t h) { (void)row, (void)h; }
void put_dot(int16_t x, int16_t y, uint8_t c) { (void)x, (void)y, (void)c; }
void circle(int16_t x, int16_t y, uint8_t r, uint8_t c) { (void)x, (void)y, (void)r, (void)c; }
void put_disc(int16_t x, int16_t y, uint8_t r, uint8_t c) { (void)x, (void)y, (void)r, (void)c; }

uint8_t sp_mmu_slot_get(uint8_t slot) { return slot; }
int8_t sp_mmu_slot_map(uint8_t slot, uint8_t page) { (void)slot, (void)page; return 0; }
uint8_t sp_joy1_read(void) { return 0; }

void *sp_far16(sp_far16_fn_t f, uint8_t page) { (void)page; return f(); }

uint8_t card_load(const char *name)
{
    char s[FILE_NAME_MOST];

    file_name_make(s, name);
    if (!host_file_there || (*name && strcmp(s, host_file_name)))
        return FILE_MISSING;
    memcpy(record, host_file, RECORD_LENGTH);
    return record_right() ? FILE_DONE : FILE_BAD;
}
uint8_t card_save(const char *name)
{
    file_name_make(host_file_name, name);
    memcpy(host_file, record, RECORD_LENGTH);
    host_file_there = 1;
    return FILE_DONE;
}
