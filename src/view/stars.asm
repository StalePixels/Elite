; Stardust. A star has x, y and z in 8.8, 6 bytes: x from -128 to 127 from the
; centre, y up from -64 to 63 in the view, z from 255 down to 1.
;
; void stars_move(void);    moves star_count stars by the numbers below
; void stars_draw(void);    draws them, and writes down where
; void stars_clear(void);   takes away those at star_list
; uint16_t star_random(void);

SECTION BANK_16

PUBLIC _stars_move
PUBLIC _stars_draw
PUBLIC _stars_clear
PUBLIC _star_random
PUBLIC _stars
PUBLIC _star_count
PUBLIC _star_ahead
PUBLIC _star_way
PUBLIC _star_turn
PUBLIC _star_turn_back
PUBLIC _star_shift
PUBLIC _star_slide
PUBLIC _star_list
PUBLIC _star_seed

EXTERN mulhi_s
EXTERN reciprocal_low

_stars:             defs 96
_star_count:        defb 0
_star_ahead:        defw 0      ; how far we went, 8.8
_star_way:          defb 0      ; 0 out from the centre, 1 to it, 2 left, 3 right
_star_turn:         defw 0      ; angle, 65536 for 1
_star_turn_back:    defb 0      ; not 0: the angle is negative
_star_shift:        defw 0      ; y of all stars goes up by this, 8.8
_star_slide:        defw 0      ; the least step to a side, 8.8
_star_list:         defw 0      ; a count, then the address of each pixel
_star_seed:         defw 0x5AC3
ratio:              defw 0

_stars_move:
    push ix
    ld ix,_stars
    ld a,(_star_count)
    ld b,a
star_next:
    push bc
    call star_move
    call c,star_new
    ld de,6
    add ix,de
    pop bc
    djnz star_next
    pop ix
    ret

; Moves the star at IX. Carry when it has left.
star_move:
    ld a,(ix+5)
    or a
    scf
    ret z
    ; ratio = ahead / z, 65536 for 1
    ld l,a
    ld h,reciprocal_low / 256
    ld c,(hl)
    inc h
    ld b,(hl)
    ld a,(_star_ahead+1)
    ld d,a
    cp (ix+5)
    ccf
    ret c                       ; we go past it
    ld e,b
    mul d,e
    ld h,e
    ld l,0
    ld d,a
    ld e,c
    mul d,e
    add hl,de
    ld a,(_star_ahead)
    ld d,a
    ld e,b
    mul d,e
    add hl,de
    ld d,a
    ld e,c
    mul d,e
    ld a,d
    add hl,a
    ld (ratio),hl
    ld a,(_star_way)
    cp 2
    jp nc,star_side
    or a
    jr nz,star_in
    ld b,h
    ld c,l
    ld l,(ix+0)
    ld h,(ix+1)
    push hl
    call mulhi_s
    pop de
    or a
    adc hl,de
    scf
    ret pe
    ld (ix+0),l
    ld (ix+1),h
    ld bc,(ratio)
    ld l,(ix+2)
    ld h,(ix+3)
    push hl
    call mulhi_s
    pop de
    or a
    adc hl,de
    scf
    ret pe
    ld (ix+2),l
    ld (ix+3),h
    ld l,(ix+4)
    ld h,(ix+5)
    ld de,(_star_ahead)
    or a
    sbc hl,de
    ret c
    ld (ix+4),l
    ld (ix+5),h
    jp star_turned
star_in:
    ld b,h
    ld c,l
    ld l,(ix+0)
    ld h,(ix+1)
    push hl
    call mulhi_s
    ex de,hl
    pop hl
    or a
    sbc hl,de
    ld (ix+0),l
    ld (ix+1),h
    ld bc,(ratio)
    ld l,(ix+2)
    ld h,(ix+3)
    push hl
    call mulhi_s
    ex de,hl
    pop hl
    or a
    sbc hl,de
    ld (ix+2),l
    ld (ix+3),h
    ld l,(ix+4)
    ld h,(ix+5)
    ld de,(_star_ahead)
    add hl,de
    ret c
    ld (ix+4),l
    ld (ix+5),h
    jp star_turned
star_side:
    srl h                       ; 128 pixels for a ratio of 1
    rr l
    ld de,(_star_slide)
    add hl,de
    ex de,hl
    ld l,(ix+0)
    ld h,(ix+1)
    or a
    bit 0,a
    jr nz,star_right
    sbc hl,de
    scf
    ret pe
    jr star_slid
star_right:
    adc hl,de
    scf
    ret pe
star_slid:
    ld (ix+0),l
    ld (ix+1),h
star_turned:
    ld hl,(_star_turn)
    ld a,h
    or l
    jr z,star_shifted
    ld b,h
    ld c,l
    ld l,(ix+2)
    ld h,(ix+3)
    call mulhi_s
    ex de,hl
    ld l,(ix+0)
    ld h,(ix+1)
    ld a,(_star_turn_back)
    or a
    jr nz,star_back_x
    sbc hl,de
    jr star_x
star_back_x:
    adc hl,de
star_x:
    scf
    ret pe
    ld (ix+0),l
    ld (ix+1),h
    ld bc,(_star_turn)
    call mulhi_s
    ex de,hl
    ld l,(ix+2)
    ld h,(ix+3)
    ld a,(_star_turn_back)
    or a
    jr nz,star_back_y
    adc hl,de
    jr star_y
star_back_y:
    sbc hl,de
star_y:
    scf
    ret pe
    ld (ix+2),l
    ld (ix+3),h
star_shifted:
    ld l,(ix+2)
    ld h,(ix+3)
    ld de,(_star_shift)
    or a
    adc hl,de
    scf
    ret pe
    ld (ix+2),l
    ld (ix+3),h
    or a
    ret

; A new star at IX. It comes in where the motion brings stars from.
star_new:
    call _star_random
    ld (ix+0),h
    ld (ix+2),l
    ld a,(_star_way)
    or a
    jr nz,star_new_edge
    ; ahead: near the centre, far away
    call _star_random
    ld a,h
    and 0x7F
    sub 0x40
    ld (ix+1),a
    ld a,l
    and 0x3F
    sub 0x20
    ld (ix+3),a
    call _star_random
    ld a,h
    or 0x80
    ld (ix+5),a
    ld a,(_star_shift+1)        ; a fast turn: anywhere in the half they come from
    ld c,a
    ld a,(_star_shift)
    ld b,a
    ld a,c
    or a
    jp p,star_new_up
    ld a,b
    neg
    ld b,a
star_new_up:
    ld a,b
    cp 0x80
    ret c
    ld a,l
    and 0x3F
    bit 7,c
    jr nz,star_new_y            ; the stars go down: from above
    neg
star_new_y:
    ld (ix+3),a
    ret
star_new_edge:
    cp 2
    jr nc,star_new_side
    ; behind: at an edge, not far
    call _star_random
    ld a,h
    or 0x40
    ld (ix+5),a
    bit 0,l
    jr z,star_new_flat
    ld a,h
    rrca
    and 0x7F
    sub 0x40
    ld (ix+3),a
    ld a,127
    bit 1,l
    jr z,star_new_x
    neg
star_new_x:
    ld (ix+1),a
    ret
star_new_flat:
    ld (ix+1),h
    ld a,63
    bit 1,l
    jr z,star_new_y
    neg
    jr star_new_y
star_new_side:
    ld a,127                    ; to the left: from the right edge
    jr z,star_new_from
    neg
star_new_from:
    ld (ix+1),a
    call _star_random
    ld a,l
    and 0x7F
    sub 0x40
    ld (ix+3),a
    ld a,h
    or 0x40
    ld (ix+5),a
    ret

_star_random:
    ld hl,(_star_seed)
    ld a,h
    rra
    ld a,l
    rra
    xor h
    ld h,a
    ld a,l
    rra
    ld a,h
    rra
    xor l
    ld l,a
    xor h
    ld h,a
    ld (_star_seed),hl
    ret

; A star that is near is 2 pixels wide, one far away is dark. Only on black.
_stars_draw:
    ld iy,_stars
    ld hl,(_star_list)
    push hl
    inc hl
    ld a,(_star_count)
    ld b,a
star_draw:
    ld a,(iy+3)
    neg
    add a,64
    jp m,star_drawn
    ld d,a
    ld a,(iy+1)
    xor 0x80
    ld e,a
    ld a,(iy+5)
    cp 0x58
    jr c,star_near
    cp 0xA0
    ld c,2
    jr c,star_put
    inc c
star_put:
    ld a,(de)
    or a
    jr nz,star_drawn            ; the sun or the planet is before it
    ld a,c
    ld (de),a
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
star_drawn:
    push de
    ld de,6
    add iy,de
    pop de
    djnz star_draw
star_end:
    pop de                      ; the count: the length of the list, halved
    or a
    sbc hl,de
    ld a,l
    srl a
    ld (de),a
    ret
star_near:
    ld c,1
    ld a,(de)
    or a
    jr nz,star_drawn
    inc e
    jr z,star_edge
    ld a,c
    ld (de),a
star_edge:
    dec e
    jr star_put

; Each entry of the list is up to 2 x 2 pixels.
_stars_clear:
    ld hl,(_star_list)
    ld a,(hl)
    or a
    ret z
    ld b,a
    xor a
    ld (hl),a
star_clear:
    inc hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    xor a
    ld (de),a
    inc e
    ld (de),a
    inc d
    jp m,star_cleared           ; row 128 is not ours
    ld (de),a
    dec e
    ld (de),a
star_cleared:
    djnz star_clear
    ret
