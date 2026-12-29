; The moves of a pass, and what lies between two passes.
;
; void turn_place(int32_t *place) __z88dk_fastcall;
; void turn_axes(int8_t *axes) __z88dk_fastcall;
; void roll_axes(int8_t *axes) __z88dk_fastcall;
; void mix_place(int32_t *place) __z88dk_fastcall;
; void mix_axes(int8_t *axes) __z88dk_fastcall;
; void cross_axes(void);
; void place_of(int32_t *to, const coord_t *from) __z88dk_callee;
; uint8_t near_place(int32_t *place) __z88dk_fastcall;
; uint8_t near_axes(int8_t *axes) __z88dk_fastcall;
;
; A place is x, y, z, each a signed long. The axes are nose, roof and side of
; 3 signed bytes each, 127 for 1.

SECTION BANK_12_L

PUBLIC _turn_place
PUBLIC _turn_axes
PUBLIC _roll_axes
PUBLIC _mix_place
PUBLIC _mix_axes
PUBLIC _cross_axes
PUBLIC _place_of
PUBLIC _near_place
PUBLIC _near_axes
PUBLIC _m_limit
PUBLIC _m_roll
PUBLIC _m_pitch
PUBLIC _m_ahead
PUBLIC _m_own_roll
PUBLIC _m_own_pitch
PUBLIC _m_part
PUBLIC _m_place
PUBLIC _m_axes

_m_roll:        defb 0          ; our roll and pitch in this pass, signed
_m_pitch:       defb 0
_m_ahead:       defb 0          ; how far we go
_m_own_roll:    defb 0          ; the ship's own turn, signed, / 128
_m_own_pitch:   defb 0
_m_part:        defb 0          ; what is over of this pass, 0 to 64 for all
_m_place:       defs 12         ; result of mix_place: 8 for 1
_m_axes:        defs 9          ; result of mix_axes and cross_axes
_m_limit:       defw 0          ; of near_place

; Our own turn and way, for a place at HL: z -= y * pitch / 256,
; x -= y * roll / 128, y += x * roll / 128, y += z * pitch / 256, z -= ahead.
_turn_place:
    push ix
    push hl
    pop ix
    push hl
    pop iy
    ld de,8
    add ix,de                   ; z
    ld de,4
    add iy,de                   ; y
    ld a,(_m_pitch)
    neg
    call shear
    ld de,-8
    add ix,de                   ; x
    ld a,(_m_roll)
    add a,a
    neg
    call shear
    push ix
    ex (sp),iy
    pop ix                      ; IX is y and IY is x
    ld a,(_m_roll)
    add a,a
    call shear
    ld de,8
    add iy,de                   ; z
    ld a,(_m_pitch)
    call shear
    ld a,(_m_ahead)
    ld e,a
    ld a,(iy+0)
    sub e
    ld (iy+0),a
    jr nc,place_done
    ld a,(iy+1)
    sub 1
    ld (iy+1),a
    jr nc,place_done
    ld a,(iy+2)
    sub 1
    ld (iy+2),a
    jr nc,place_done
    dec (iy+3)
place_done:
    pop ix
    ret

; The long at IX += the long at IY * A / 256. A is signed, up to 62.
shear:
    or a
    ret z
    ld c,a
    jp p,shear_1
    neg
shear_1:
    ld b,a
    ld d,(iy+0)
    ld e,b
    mul d,e
    ld l,d
    ld d,(iy+1)
    ld e,b
    mul d,e
    ld a,e
    add a,l
    ld l,a
    ld a,d
    adc a,0
    ld h,a
    ld d,(iy+2)
    ld e,b
    mul d,e
    ld a,e
    add a,h
    ld h,a
    ld a,d
    adc a,0
    push hl
    ld l,a
    ld d,(iy+3)
    ld e,b
    mul d,e
    ld a,e
    add a,l
    ld e,a
    ld a,d
    adc a,0
    bit 7,(iy+3)
    jr z,shear_2
    sub b
shear_2:
    ld d,a
    pop hl                      ; DE HL is the product / 256
    bit 7,c
    jr nz,shear_less
    ld a,(ix+0)
    add a,l
    ld (ix+0),a
    ld a,(ix+1)
    adc a,h
    ld (ix+1),a
    ld a,(ix+2)
    adc a,e
    ld (ix+2),a
    ld a,(ix+3)
    adc a,d
    ld (ix+3),a
    ret
shear_less:
    ld a,(ix+0)
    sub l
    ld (ix+0),a
    ld a,(ix+1)
    sbc a,h
    ld (ix+1),a
    ld a,(ix+2)
    sbc a,e
    ld (ix+2),a
    ld a,(ix+3)
    sbc a,d
    ld (ix+3),a
    ret

; Our turn, for the three axes at HL: as for a place, with half of the pitch
; and / 128 for all.
_turn_axes:
    push ix
    push hl
    pop ix
    ld a,(_m_pitch)
    ld c,a
    ld a,(_m_roll)
    or c
    jr z,turn_none
    ld b,3
turn_axis:
    push bc
    ld a,(_m_pitch)
    bit 7,a
    jr z,turn_down
    inc a                       ; half of the size, without its fraction
turn_down:
    sra a
    ld (turn_half+1),a
    ld c,a
    ld e,(ix+1)
    call part
    neg
    add a,(ix+2)
    call top
    ld (ix+2),a
    ld a,(_m_roll)
    ld c,a
    ld e,(ix+1)
    call part
    neg
    add a,(ix+0)
    call top
    ld (ix+0),a
    ld a,(_m_roll)
    ld c,a
    ld e,(ix+0)
    call part
    add a,(ix+1)
    call top
    ld (ix+1),a
turn_half:
    ld c,0
    ld e,(ix+2)
    call part
    add a,(ix+1)
    call top
    ld (ix+1),a
    ld de,3
    add ix,de
    pop bc
    djnz turn_axis
turn_none:
    pop ix
    ret

; The ship's own turn, for the axes at HL: nose -= roof * pitch,
; side -= roof * roll, roof += side * roll, roof += nose * pitch, all / 128.
_roll_axes:
    push ix
    push hl
    pop ix
    ld a,(_m_own_roll)
    ld c,a
    ld a,(_m_own_pitch)
    or c
    jr z,turn_none
    ld b,3
roll_axis:
    push bc
    ld a,(_m_own_pitch)
    ld c,a
    ld e,(ix+3)
    call part
    neg
    add a,(ix+0)
    call top
    ld (ix+0),a
    ld a,(_m_own_roll)
    ld c,a
    ld e,(ix+3)
    call part
    neg
    add a,(ix+6)
    call top
    ld (ix+6),a
    ld a,(_m_own_roll)
    ld c,a
    ld e,(ix+6)
    call part
    add a,(ix+3)
    call top
    ld (ix+3),a
    ld a,(_m_own_pitch)
    ld c,a
    ld e,(ix+0)
    call part
    add a,(ix+3)
    call top
    ld (ix+3),a
    inc ix
    pop bc
    djnz roll_axis
    pop ix
    ret

; After an ADD to A: what went over the top stays at 127 or -127.
top:
    ret po
    ld a,127
    ret nc                      ; the carry is the sign of the true sum
    ld a,-127
    ret

; A = E * C / 128, rounded, both signed.
part:
    ld a,e
    xor c
    ld b,a
    bit 7,e
    jr z,part_1
    xor a
    sub e
    ld e,a
part_1:
    ld a,c
    or a
    jp p,part_2
    neg
part_2:
    ld d,a
    mul d,e
    ld hl,64
    add hl,de
    add hl,hl
    ld a,h
    bit 7,b
    ret z
    neg
    ret

; m_place = (the place at HL * (64 - part) + the one after it * part) / 8.
_mix_place:
    push ix
    push hl
    pop ix
    ld iy,_m_place
    ld b,3
mix_long:
    push bc
    ld a,(_m_part)
    ld c,a
    ld a,64
    sub c
    ld b,a                      ; B of the first, C of the second
    ld d,(ix+0)
    ld e,b
    mul d,e
    ex de,hl
    ld d,(ix+12)
    ld e,c
    mul d,e
    add hl,de
    ld a,l
    ld (mix_low+1),a
    ld l,h
    ld h,0
    ld d,(ix+1)
    ld e,b
    mul d,e
    add hl,de
    ld d,(ix+13)
    ld e,c
    mul d,e
    add hl,de
    ld (iy+1),l
    ld l,h
    ld h,0
    ld d,(ix+2)
    ld e,b
    mul d,e
    add hl,de
    ld d,(ix+14)
    ld e,c
    mul d,e
    add hl,de
    ld (iy+2),l
    ld l,h
    ld d,(ix+3)
    ld e,b
    mul d,e
    add hl,de
    ld d,(ix+15)
    ld e,c
    mul d,e
    add hl,de
    ld a,l                      ; A, two bytes and mix_low: / 8
    ld h,(iy+2)
    ld l,(iy+1)
mix_low:
    ld e,0
    sra a
    rr h
    rr l
    rr e
    sra a
    rr h
    rr l
    rr e
    sra a
    rr h
    rr l
    rr e
    ld (iy+0),e
    ld (iy+1),l
    ld (iy+2),h
    ld (iy+3),a
    ld de,4
    add ix,de
    add iy,de
    pop bc
    dec b
    jp nz,mix_long
    pop ix
    ret

; Nose and roof of m_axes = those at HL * (64 - part) + those 9 after * part, / 64.
_mix_axes:
    push ix
    push hl
    pop ix
    ld iy,_m_axes
    ld a,(_m_part)
    ld c,a
    ld a,64
    sub c
    ld (mix_first+1),a
    ld b,6
mix_byte:
    ld a,(ix+0)
    add a,128
    ld d,a
mix_first:
    ld e,0
    mul d,e
    ex de,hl
    ld a,(ix+9)
    add a,128
    ld d,a
    ld e,c
    mul d,e
    add hl,de
    ld a,32
    add hl,a
    add hl,hl
    add hl,hl
    ld a,h
    sub 128
    ld (iy+0),a
    inc ix
    inc iy
    djnz mix_byte
    pop ix
    ret

; side = roof x nose, in m_axes.
_cross_axes:
    ld iy,_m_axes
    ld d,(iy+4)
    ld e,(iy+2)
    ld b,(iy+5)
    ld c,(iy+1)
    call cross_1
    ld (iy+6),a
    ld d,(iy+5)
    ld e,(iy+0)
    ld b,(iy+3)
    ld c,(iy+2)
    call cross_1
    ld (iy+7),a
    ld d,(iy+3)
    ld e,(iy+1)
    ld b,(iy+4)
    ld c,(iy+0)
    call cross_1
    ld (iy+8),a
    ret
; A = (D * E - B * C) / 128
cross_1:
    call signed_mul
    push hl
    ld d,b
    ld e,c
    call signed_mul
    ex de,hl
    pop hl
    or a
    sbc hl,de
    ld de,64
    add hl,de
    or a
    adc hl,hl
    ld a,h
    ret po
    rla                         ; an axis a little longer than 1
    ld a,127
    ret c
    ld a,-127
    ret
; HL = D * E, signed
signed_mul:
    ld a,d
    xor e
    push af
    bit 7,d
    jr z,signed_1
    xor a
    sub d
    ld d,a
signed_1:
    bit 7,e
    jr z,signed_2
    xor a
    sub e
    ld e,a
signed_2:
    mul d,e
    pop af
    ex de,hl
    rla
    ret nc
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
    ret

; 3 coordinates, each a magnitude of 23 bits with the sign on top, to longs.
_place_of:
    pop bc
    pop hl
    pop de
    push bc
    ld b,3
of_next:
    push bc
    ld a,(de)
    ld (hl),a
    inc de
    inc hl
    ld a,(de)
    ld (hl),a
    inc de
    inc hl
    ld a,(de)
    inc de
    ld c,a
    and 0x7F
    ld (hl),a
    inc hl
    ld (hl),0
    bit 7,c
    jr z,of_done
    dec hl
    dec hl
    dec hl
    ld b,4
    or a                        ; 0 - the long
of_minus:
    ld a,0
    sbc a,(hl)
    ld (hl),a
    inc hl
    djnz of_minus
    dec hl
of_done:
    inc hl
    pop bc
    djnz of_next
    ret

; 1 when the place at HL and the one after it are less than m_limit apart on
; each axis.
_near_place:
    push hl
    pop iy
    ld b,3
near_long:
    ld l,(iy+0)
    ld h,(iy+1)
    ld e,(iy+12)
    ld d,(iy+13)
    or a
    sbc hl,de
    ld a,(iy+2)
    sbc a,(iy+14)
    ld c,a
    ld a,(iy+3)
    sbc a,(iy+15)
    ld d,a
    or c
    jr z,near_test
    ld a,c
    and d
    inc a
    jr nz,near_not
    xor a                       ; a small number below 0
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
near_test:
    ld de,(_m_limit)
    or a
    sbc hl,de
    jr nc,near_not
    ld de,4
    add iy,de
    djnz near_long
    ld l,1
    ret
near_not:
    ld l,0
    ret

; 1 when nose and roof of the axes at HL are within 30 of those 9 after.
_near_axes:
    ld b,6
    ld d,h
    ld e,l
    ld a,9
    add hl,a
near_axis:
    ld a,(de)
    sub (hl)
    jp pe,near_not
    add a,30
    cp 61
    jr nc,near_not
    inc hl
    inc de
    djnz near_axis
    ld l,1
    ret
