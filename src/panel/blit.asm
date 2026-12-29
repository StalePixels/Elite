; The inner loops of the panel. panel.h says what each routine takes. The code
; is in the bank of the panel, at 0xC000, and the panel is at 0x4000.

SECTION BANK_19

PUBLIC _run_draw
PUBLIC _stamp_draw
PUBLIC _sprites_send
PUBLIC _scanner_place
PUBLIC _blip_scale

EXTERN _run_at
EXTERN _run_n
EXTERN _run_ramp
EXTERN _run_shades
EXTERN _stamp_at
EXTERN _stamp_from
EXTERN _stamp_w
EXTERN _stamp_h
EXTERN _sprite_bytes
EXTERN _blip_first
EXTERN _blip_to
EXTERN _turn_x
EXTERN _turn_y
EXTERN _turn_z

defc PORT_SLOT = 0x303B
defc PORT_ATTRIBUTE = 0x57
defc SPRITE_LENGTH = 29 * 5     ; SPRITES * 5 in panel.h
defc CLEAR = 0xE3
defc STICK_MOST = 16            ; rows in the longest pattern of a stick
defc HIDDEN = 0x40              ; attribute 3: hidden, with 5 bytes
; The pixel of a ship that is where we are. A negative x starts one further.
defc SCAN_X = 123 + 32          ; the column of a sprite
defc SCAN_Y = 37 + 128 + 32     ; the row of a sprite

; void run_draw(void)
; Keeps IX and IY.
_run_draw:
    ld a,(_run_n)
    or a
    ret z
    ld hl,(_run_at)
    ld de,(_run_shades)
    ld c,5
run_row:
    push hl
    ld a,(_run_ramp)
    ex de,hl
    add a,(hl)
    inc hl
    ex de,hl
    push af
    ld a,(_run_n)
    ld b,a
    pop af
run_pixel:
    ld (hl),a
    inc l
    djnz run_pixel
    pop hl
    inc h
    dec c
    jr nz,run_row
    ret

; void run_draw(void)
; {
;     uint8_t *to = (uint8_t *)run_at, row;
;
;     for (row = 0; row < 5; ++row, to += 256)
;         if (run_n)
;             memset(to, run_ramp + run_shades[row], run_n);
; }

; void stamp_draw(void)
; Keeps IX and IY.
_stamp_draw:
    ld hl,(_stamp_from)
    ld de,(_stamp_at)
    ld a,(_stamp_h)
stamp_row:
    push af
    push de
    ld a,(_stamp_w)
    ld c,a
    ld b,0
    ld a,CLEAR
    ldirx
    pop de
    inc d
    pop af
    dec a
    jr nz,stamp_row
    ret

; void stamp_draw(void)
; {
;     const uint8_t *from = stamp_from;
;     uint8_t *to = (uint8_t *)stamp_at, x, y;
;
;     for (y = stamp_h; y; --y, to += 256)
;         for (x = 0; x < stamp_w; ++x, ++from)
;             if (*from != 0xE3)
;                 to[x] = *from;
; }

; HL = H * L, signed: the unsigned product, less 256 times the other byte for
; each negative one.
; Keeps BC, IX and IY.
mul_signed:
    ld d,h
    ld e,l
    mul d,e
    xor a
    bit 7,h
    jr z,mul_first
    sub l
mul_first:
    bit 7,l
    jr z,mul_second
    sub h
mul_second:
    add a,d
    ld h,a
    ld l,e
    ret

; static int16_t mul_signed(uint16_t pair)
; {
;     return (int8_t)(pair >> 8) * (int8_t)pair;
; }

; void sprites_send(void)
; Keeps DE, IX and IY.
_sprites_send:
    ld bc,PORT_SLOT
    xor a
    out (c),a
    ld hl,_sprite_bytes
    ld bc,SPRITE_LENGTH * 256 + PORT_ATTRIBUTE
    otir
    ret

; void sprites_send(void)
; {
;     IO_SPRITE_SLOT = 0;
;     z80_otir(sprite_bytes, __IO_SPRITE_ATTRIBUTE, SPRITES * 5);
; }

; uint8_t blip_scale(const ship_t *ship) __z88dk_fastcall
; The first 9 bytes of a ship are x, y and z: a low byte, a high byte, and the
; sign in bit 7 of the third.
; Keeps IX and IY.
_blip_scale:
    ld b,h
    ld c,l
    inc hl
    ld a,(hl)
    cp 0x40
    jr nc,blip_far
    ld d,a
    ld e,a
    mul d,e
    ld (scan_wide),de
    inc hl
    inc hl
    inc hl
    ld a,(hl)
    cp 0x40
    jr nc,blip_far
    inc hl
    inc hl
    inc hl
    ld a,(hl)
    cp 0x40
    jr nc,blip_far
    ld d,a
    ld e,a
    mul d,e
    ld hl,(scan_wide)
    add hl,de
    ld de,0x1600
    or a
    sbc hl,de
    jr nc,blip_far
    ld de,(_blip_to)
    ld h,b
    ld l,c
    ; x / 2 + x / 4
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    ld a,(hl)
    inc hl
    push hl
    srl b
    rr c
    ld h,b
    ld l,c
    call blip_store
    pop hl
    call blip_high
    call blip_high
    ld l,1
    ret
blip_far:
    ld l,0
    ret

; The next coordinate from HL: a quarter and a sixteenth of it.
blip_high:
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    ld a,(hl)
    inc hl
    push hl
    srl b
    rr c
    srl b
    rr c
    ld h,b
    ld l,c
    srl b
    rr c
    call blip_store
    pop hl
    ret

; HL + BC / 2 with the sign in bit 7 of A, to DE. A 0 that is negative becomes
; -1, because the two signs have different pixels for it.
blip_store:
    srl b
    rr c
    add hl,bc
    rla
    jr nc,blip_write
    ld a,h
    or l
    jr nz,blip_negative
    inc l
blip_negative:
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
blip_write:
    ld a,l
    ld (de),a
    inc de
    ld a,h
    ld (de),a
    inc de
    ret

; uint8_t blip_scale(const ship_t *ship) __z88dk_fastcall
; {
;     int16_t *to = &blip_to->x;
;     uint8_t x = ship->pos[0].lo >> 8, z = ship->pos[2].lo >> 8, i;
;
;     if (x >= 0x40 || z >= 0x40 || ship->pos[1].lo >> 8 >= 0x40 || x * x + z * z >= 0x1600)
;         return 0;
;     for (i = 0; i < 3; ++i) {
;         uint16_t v = ship->pos[i].lo;
;         int16_t r = i ? (v >> 2) + (v >> 4) : (v >> 1) + (v >> 2);
;
;         to[i] = !(ship->pos[i].hi & 0x80) ? r : r ? -r : -1;
;     }
;     return 1;
; }

; void scanner_place(void)
; Writes the attributes of 8 ships, 15 bytes each: two sticks, then the dot.
; Each coordinate is a word with 256 for a pixel. Whole pixels of the other
; coordinate, rounded, take part in the products.
; Keeps IX and IY.
_scanner_place:
    ld hl,_sprite_bytes
    ld (scan_to),hl
    ld hl,(_blip_first)
    ld b,8
scan_ship:
    push bc
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld (scan_wide),de
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld (scan_high),de
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    ld (scan_deep),bc
    ld a,(hl)
    inc hl
    ld (scan_slice),a
    ld a,(hl)
    inc hl
    push hl
    or a
    jr nz,scan_shows
    ld hl,(scan_to)
    ld de,5
    inc hl
    inc hl
    inc hl
    ld (hl),HIDDEN
    add hl,de
    ld (hl),HIDDEN
    add hl,de
    ld (hl),HIDDEN
    inc hl
    inc hl
    jp scan_next

scan_shows:
    ld a,(_turn_x)
    or a
    jr z,scan_pitch
    ; x less y * turn_x
    ld l,a
    ld a,e
    add a,a                     ; carry: at least half a pixel more
    ld a,d
    adc a,0
    ld h,a
    call mul_signed            ; keeps bc
    ex de,hl
    ld hl,(scan_wide)
    ld b,h
    ld c,l
    or a
    sbc hl,de
    ld (scan_wide),hl
    ; y plus x * turn_y / 8, with x from before
    ld a,(_turn_y)
    ld l,a
    ld a,c
    add a,a
    ld a,b
    adc a,0
    ld h,a
    call mul_eighth
    ld de,(scan_high)
    ld b,d
    ld c,e
    add hl,de
    ld (scan_high),hl
    ld d,b
    ld e,c                      ; y from before
scan_pitch:
    ld a,(_turn_z)
    or a
    jr z,scan_pixels
    ; z less y * turn_z / 8
    ld l,a
    ld a,e
    add a,a
    ld a,d
    adc a,0
    ld h,a
    call mul_eighth
    ex de,hl
    ld hl,(scan_deep)
    ld b,h
    ld c,l
    or a
    sbc hl,de
    ld (scan_deep),hl
    ; y plus z * turn_z / 8, with z from before
    ld a,(_turn_z)
    ld l,a
    ld a,c
    add a,a
    ld a,b
    adc a,0
    ld h,a
    call mul_eighth
    ld de,(scan_high)
    add hl,de
    ld (scan_high),hl

scan_pixels:
    ; D = column, E = row at the plane, A = rows of the stick, up when positive.
    ld hl,(scan_wide)
    call whole_pixels
    add a,SCAN_X
    bit 7,h
    jr z,scan_right
    inc a
scan_right:
    ld d,a
    ld hl,(scan_deep)
    call whole_pixels
    neg
    add a,SCAN_Y
    ld e,a
    ld hl,(scan_high)
    call whole_pixels
    or a
    jp m,scan_down
    ; B = row of the dot, C = rows of the stick, E = its top.
    ld c,a
    ld a,e
    sub c
    ld b,a
    inc a
    ld e,a
    jr scan_write
scan_down:
    neg
    ld c,a
    add a,e
    ld b,a
scan_write:
    ld hl,(scan_to)
    ld a,c
    or a
    jr z,scan_no_stick
    cp STICK_MOST + 1
    jr c,scan_one_stick
    ld a,STICK_MOST - 1
    push bc
    call stick_write
    pop bc
    ld a,e
    add a,STICK_MOST
    ld e,a
    ld a,c
    sub STICK_MOST + 1
    cp STICK_MOST
    jr c,scan_second
    ld a,STICK_MOST - 1
scan_second:
    call stick_write
    jr scan_dot
scan_no_stick:
    inc hl
    inc hl
    inc hl
    ld (hl),HIDDEN
    inc hl
    inc hl
    jr scan_hide_second
scan_one_stick:
    dec a
    call stick_write
scan_hide_second:
    inc hl
    inc hl
    inc hl
    ld (hl),HIDDEN
    inc hl
    inc hl
scan_dot:
    ld a,d
    sub 2
    ld (hl),a
    inc hl
    ld a,b
    dec a
    ld (hl),a
    inc hl
    ld a,(scan_slice)
    ld (hl),a
    inc hl
    ld (hl),0xC0 + STICK_MOST / 2       ; the dot is the pattern after the sticks
    inc hl
    ld (hl),0x80
    inc hl
scan_next:
    ld (scan_to),hl
    pop hl
    pop bc
    dec b
    jp nz,scan_ship
    ret

; Writes a sprite at (D, E) with 4-bit pattern A to HL. No column here is over
; 255, so bit 0 of attribute 2 is 0.
; Changes A, C and HL.
stick_write:
    ld (hl),d
    inc hl
    ld (hl),e
    inc hl
    ld c,a
    ld a,(scan_slice)
    ld (hl),a
    inc hl
    ld a,c
    srl a
    ld c,0x80
    jr nc,stick_even
    ld c,0xC0
stick_even:
    or 0xC0
    ld (hl),a
    inc hl
    ld (hl),c
    inc hl
    ret

; A = the whole pixels of HL, towards 0 for both signs.
; Keeps HL, BC and DE.
whole_pixels:
    ld a,h
    bit 7,h
    ret z
    inc l
    dec l
    ret z
    inc a
    ret

; HL = H * L / 8, signed.
; Keeps BC.
mul_eighth:
    call mul_signed
    sra h
    rr l
    sra h
    rr l
    sra h
    rr l
    ret

scan_to:
    defw 0
scan_wide:
    defw 0
scan_high:
    defw 0
scan_deep:
    defw 0
scan_slice:
    defb 0

; static void put(uint8_t *to, uint8_t x, uint8_t y, uint8_t slice, uint8_t pattern)
; {
;     to[0] = x;
;     to[1] = y;
;     to[2] = slice;
;     to[3] = 0xC0 | pattern >> 1;
;     to[4] = pattern & 1 ? 0xC0 : 0x80;
; }
;
; void scanner_place(void)
; {
;     const blip_t *b = blip_first;
;     uint8_t *to = sprite_bytes, n, column, row, top, length;
;
;     for (n = 8; n; --n, ++b, to += 15) {
;         int16_t x = b->x, y = b->y, z = b->z;
;         int8_t wide = (x + 128) >> 8, high = (y + 128) >> 8, deep = (z + 128) >> 8;
;
;         to[3] = to[8] = to[13] = 0x40;
;         if (!b->shows)
;             continue;
;         if (turn_x) {
;             x -= high * turn_x;
;             y += (wide * turn_y) >> 3;
;         }
;         if (turn_z) {
;             z -= (high * turn_z) >> 3;
;             y += (deep * turn_z) >> 3;
;         }
;         column = x < 0 ? SCAN_X + 1 + x / 256 : SCAN_X + x / 256;
;         top = SCAN_Y - z / 256;
;         length = abs(y / 256);
;         row = y < 0 ? top + length : top - length;
;         if (y >= 0)
;             top = row + 1;
;         if (length > 16) {
;             put(to + 5, column, top + 16, b->slice, min(length - 17, 15));
;             length = 16;
;         }
;         if (length)
;             put(to, column, top, b->slice, length - 1);
;         put(to + 10, column - 2, row - 1, b->slice, 16);
;     }
; }
