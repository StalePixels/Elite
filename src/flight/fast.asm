; The arithmetic that each ship needs many times in a pass, for the Next.
; maths.c and move.c have each routine in C, with the same results, for other
; computers.
;
; Arguments come on the stack, a byte as one byte, and the routine takes them
; off. A byte comes back in L, a word in HL. All keep IX.
; A direction is three words, and only their high bytes change.

    SECTION BANK_17

    PUBLIC _mul8
    PUBLIC _mul8_high
    PUBLIC _sm_add
    PUBLIC _sm_turn
    PUBLIC _div16
    PUBLIC _div8
    PUBLIC _shear
    PUBLIC _project
    PUBLIC _dot_of
    PUBLIC _turn_directions
    PUBLIC _turn_own
    PUBLIC _ship_square
    PUBLIC _make_length
    PUBLIC _side_make
    PUBLIC _ship_advance
    PUBLIC _heads_at

    EXTERN _heads

; uint16_t mul8(uint8_t a, uint8_t b)
; Keeps BC and IY.
_mul8:
    pop hl
    ex (sp), hl
    ex de, hl
; HL = D * E, less the smaller one when just one of them is odd. Keeps BC, IY.
mul_de:
    ld a, d
    xor e
    rra
    jr c, mul_odd
    mul d, e
    ex de, hl
    ret
mul_odd:
    ld a, e
    cp d
    jr c, mul_small
    ld a, d
mul_small:
    mul d, e
    ex de, hl
    ld e, a
    ld d, 0
    or a
    sbc hl, de
    ret

; uint8_t mul8_high(uint8_t a, uint8_t b)
; Keeps BC and IY.
_mul8_high:
    pop hl
    ex (sp), hl
    ex de, hl
    call high_de
    ld l, a
    ret
; A = the high byte of ((D + E) / 2)^2 less that of ((D - E) / 2)^2.
; Keeps BC, IY.
high_de:
    ld a, d
    add a, e
    rra
    ld h, a
    ld a, d
    sub e
    jr nc, high_less
    neg
high_less:
    srl a
    ld d, a
    ld e, a
    mul d, e
    ld l, d
    ld d, h
    ld e, h
    mul d, e
    ld a, d
    sub l
    ret

; uint8_t sm_add(uint8_t v, uint8_t sign, uint8_t m)
; Keeps IY.
_sm_add:
    pop hl
    pop bc
    dec sp
    pop af
    push hl
    ld l, a                     ; C the value, B the sign, L the size to add
    jr add_signed

; uint8_t sm_turn(uint8_t v, uint8_t by, uint8_t rate)
; Keeps IY.
_sm_turn:
    pop hl
    pop de
    dec sp
    pop af
    push hl
    ld c, e
    ld e, a
    xor d
    ld b, a
    res 7, e
    sla d
    call high_de
    ld l, a
add_signed:
    ld a, c
    xor b
    rla
    ld a, c
    jr c, add_other
    and 0x7F
    add a, l
    jp p, add_sign
    ld a, 0x7F
    jr add_sign
add_other:
    and 0x7F
    sub l
    jr nc, add_sign
    neg
    ld c, b
add_sign:
    ld l, a                     ; the size, with the sign of C
    ld a, c
    and 0x80
    or l
    ld l, a
    ret

; uint16_t div16(uint16_t n, uint8_t low, uint16_t d)
; The low bytes of the dividend go out of A and C at the top, and the quotient
; comes in at the bottom.
; Keeps IY.
_div16:
    pop bc
    pop hl
    dec sp
    pop af
    pop de
    push bc
    ld bc, 0x1000
div16_bit:
    sla c
    rla
    adc hl, hl
    jr c, div16_over
    sbc hl, de
    jr nc, div16_one
    add hl, de
    djnz div16_bit
    jr div16_end
div16_over:
    or a
    sbc hl, de
div16_one:
    inc c
    djnz div16_bit
div16_end:
    ld h, a
    ld l, c
    ret

; uint8_t div8(uint16_t n, uint8_t d)
; Keeps E and IY.
_div8:
    pop bc
    pop hl
    dec sp
    pop af
    push bc
    ld d, a
    ld b, 8
div8_bit:
    add hl, hl
    jr c, div8_one
    ld a, h
    cp d
    jr c, div8_next
div8_one:
    ld a, h
    sub d
    ld h, a
    inc l
div8_next:
    djnz div8_bit
    ret

; uint8_t shear(coord_t *to, const coord_t *from, uint8_t rate)
_shear:
    pop bc
    pop iy
    pop hl
    dec sp
    pop af
    push bc
    ld c, a
    and 0x7F
    ld b, a                     ; B the size of the rate
    jr nz, shear_go
    ld l, b
    ret
shear_go:
    ld e, (hl)
    inc hl
    ld d, (hl)
    inc hl
    ld a, (hl)
    ld l, d
    ld h, a
    xor c
    ld c, a                     ; bit 7 of C the sign of the product
    res 7, h
    push hl
    ld d, b
    call high_de
    pop hl
    push af
    push hl
    ld d, b
    ld e, l
    call mul_de
    pop de
    push hl
    ld hl, 0
    ld a, d
    or a
    jr z, shear_sum
    ld e, b
    call mul_de
shear_sum:
    pop de
    pop af
    add a, e
    ld e, a
    ld a, d
    adc a, l
    ld d, a
    ld a, h
    adc a, 0
    ld h, a                     ; HDE the size of the product
    ld a, (iy + 2)
    xor c
    rla
    jr c, shear_other

    ld a, (iy + 0)
    add a, e
    ld (iy + 0), a
    ld a, (iy + 1)
    adc a, d
    ld (iy + 1), a
    ld l, 0
    rl l
    ld a, h
    and 0x7F
    ld b, a
    ld a, c
    and 0x80
    or b
    ld b, a
    ld a, (iy + 2)
    and 0x7F
    add a, b
    add a, l
    ld (iy + 2), a
    ret

shear_other:
    ld a, (iy + 0)
    sub e
    ld (iy + 0), a
    ld a, (iy + 1)
    sbc a, d
    ld (iy + 1), a
    jr nc, shear_high
    inc h
shear_high:
    ld l, 0
    ld a, (iy + 2)
    and 0x7F
    sub h
    jr c, shear_flip
    ld b, a
    ld a, c
    cpl
    jr shear_store
shear_flip:
    cpl
    and 0x7F
    ld b, a
    xor a
    sub (iy + 0)
    ld (iy + 0), a
    ld a, 0
    sbc a, (iy + 1)
    ld (iy + 1), a
    ld a, c
shear_store:
    and 0x80
    or b
    ld (iy + 2), a
    ret

; uint8_t project(uint16_t v, uint16_t depth)
; Keeps IY.
_project:
    pop bc
    pop de
    pop hl
    push bc
    ld b, 8
project_bit:
    bit 7, h
    jr nz, project_go
    bit 7, d
    jr nz, project_full
    add hl, hl
    ex de, hl
    add hl, hl
    ex de, hl
    djnz project_bit
    jr project_go
project_full:
    set 7, h
project_go:
    ex de, hl
    ld a, h
    cp d
    ld b, 8
    jp c, div8_bit
    ld l, 255
    ret

; uint8_t dot(const uint16_t *a, const uint16_t *b)
_dot_of:
    pop bc
    pop iy
    pop hl
    push bc
; The same for IY and HL. The result is in A and L. Keeps IY.
dot_iy_hl:
    inc hl
    ld a, (hl)
    ld (work_x), a
    inc hl
    inc hl
    ld a, (hl)
    ld (work_y), a
    inc hl
    inc hl
    ld d, (hl)
    ld e, (iy + 5)
    ld a, d
    xor e
    cpl
    ld b, a                     ; bit 7 of B the sign of the sum
    sla d
    sla e
    call high_de
    ld c, a                     ; C its size
    ld a, (work_y)
    ld d, a
    ld e, (iy + 3)
    call dot_term
    ld a, (work_x)
    ld d, a
    ld e, (iy + 1)
    call dot_term
    ld a, b
    and 0x80
    srl c
    or c
    ld l, a
    ret
dot_term:
    ld a, d
    xor e
    cpl
    push af
    sla d
    sla e
    call high_de
    ld l, a
    pop af
    ld h, a
    xor b
    rla
    ld a, c
    jr c, dot_other
    add a, l
    ld c, a
    ret nc
    ld c, 255
    ret
dot_other:
    sub l
    ld c, a
    ret nc
    neg
    ld c, a
    ld b, h
    ret

; void turn_directions(uint16_t *v, uint8_t roll, uint8_t half)
_turn_directions:
    pop hl
    pop iy
    pop de
    push hl
    ld (work_roll), de
    ld b, 3
directions_next:
    push bc
    ld l, (iy + 1)
    ld h, (iy + 3)
    ld (work_x), hl
    ld a, (iy + 5)
    ld (work_z), a
    call turn_three
    ld hl, (work_x)
    ld (iy + 1), l
    ld (iy + 3), h
    ld a, (work_z)
    ld (iy + 5), a
    ld de, 6
    add iy, de
    pop bc
    djnz directions_next
    ret

; void turn_own(uint16_t *nose, uint8_t roll, uint8_t pitch)
_turn_own:
    pop hl
    pop iy
    pop de
    push hl
    ld (work_roll), de
    ld b, 3
own_next:
    push bc
    ld l, (iy + 13)
    ld h, (iy + 7)
    ld (work_x), hl
    ld a, (iy + 1)
    ld (work_z), a
    call turn_three
    ld hl, (work_x)
    ld (iy + 13), l
    ld (iy + 7), h
    ld a, (work_z)
    ld (iy + 1), a
    inc iy
    inc iy
    pop bc
    djnz own_next
    ret

; z -= y * half, x -= y * roll, y += x * roll, y += z * half. Keeps IY.
turn_three:
    ld a, (work_half)
    and 0x7F
    jr z, three_roll
    ld a, (work_half)
    xor 0x80
    ld e, a
    ld hl, (work_y)             ; L is y and H is z
    ld d, l
    ld c, h
    call turn_c
    ld (work_z), a
three_roll:
    ld a, (work_roll)
    and 0x7F
    jr z, three_half
    ld a, (work_roll)
    xor 0x80
    ld e, a
    ld hl, (work_x)             ; L is x and H is y
    ld d, h
    ld c, l
    call turn_c
    ld (work_x), a
    ld d, a
    ld a, (work_y)
    ld c, a
    ld a, (work_roll)
    ld e, a
    call turn_c
    ld (work_y), a
three_half:
    ld a, (work_half)
    ld e, a
    and 0x7F
    ret z
    ld hl, (work_y)
    ld d, h
    ld c, l
    call turn_c
    ld (work_y), a
    ret

; A and L = C and D * E / 128, with signs. Keeps IY.
turn_c:
    ld a, e
    xor d
    ld b, a
    res 7, e
    sla d
    call high_de
    ld l, a
    jp add_signed

; void ship_square(ship_t *s)
_ship_square:
    ld de, 9
    add hl, de
    push hl
    pop iy
    ld de, 6
    add hl, de
    call dot_iy_hl
    ld (work_roll), a           ; how far the roof is off
    ld b, 3
square_next:
    push bc
    ld a, (work_roll)
    ld d, a
    ld e, (iy + 1)
    xor e
    ld b, a
    ld c, (iy + 7)
    sla d
    sla e
    call high_de
    srl a
    ld l, a
    call add_signed
    ld (iy + 7), a
    inc iy
    inc iy
    pop bc
    djnz square_next
    ret

; void make_length(uint16_t *v)
_make_length:
    push hl
    pop iy
    ld a, (iy + 1)
    add a, a
    ld d, a
    ld e, a
    mul d, e
    ld c, d
    ld a, (iy + 3)
    add a, a
    ld d, a
    ld e, a
    mul d, e
    ld b, d
    ld a, (iy + 5)
    add a, a
    ld d, a
    ld e, a
    mul d, e
    ld a, d
    add a, b
    add a, c
    sra a                       ; the sum has a sign here
    sra a
    neg
    xor 0x80
    ld c, a
    ld b, 3
length_next:
    ld a, (iy + 1)
    add a, a
    ld e, a
    ld d, c
    call mul_de
    sla h
    ld a, (iy + 1)
    rla
    rr h
    ld (iy + 1), h
    inc iy
    inc iy
    djnz length_next
    ret

; void side_make(ship_t *s)
; The nose is at 9, the roof at 15 and the side at 21.
_side_make:
    push hl
    pop iy
    ld d, (iy + 14)
    ld e, (iy + 18)
    ld b, (iy + 12)
    ld c, (iy + 20)
    call cross
    ld (iy + 22), a
    ld d, (iy + 10)
    ld e, (iy + 20)
    ld b, (iy + 14)
    ld c, (iy + 16)
    call cross
    ld (iy + 24), a
    ld d, (iy + 12)
    ld e, (iy + 16)
    ld b, (iy + 10)
    ld c, (iy + 18)
    call cross
    ld (iy + 26), a
    ret

; A = (D * E - B * C) / 127, with signs. Keeps IY.
cross:
    ld a, b
    xor c
    ld h, a
    cpl
    ld l, a                     ; bit 7 of L the sign of -B * C
    ld a, d
    xor e
    xor h
    ld h, a                     ; bit 7 of H: the two have the same sign
    push hl
    sla b
    sla c
    sla d
    sla e
    push de
    ld d, b
    ld e, c
    call mul_de
    pop de
    push hl
    call mul_de
    pop de
    pop bc
    bit 7, b
    jr z, cross_less
    add hl, de
    ld a, h
    jr nc, cross_sign
    ld a, 255
    jr cross_sign
cross_less:
    ex de, hl
    or a
    sbc hl, de
    ld a, h
    jr nc, cross_sign
    add hl, de
    ex de, hl
    or a
    sbc hl, de
    ld a, c
    cpl
    ld c, a
    ld a, h
cross_sign:
    srl a
    ld b, a
    ld a, c
    and 0x80
    or b
    ret

; void ship_advance(ship_t *s)
; The place is at 0, the nose at 9 and the speed at 27. move.c says why the low
; byte of the nose matters.
_ship_advance:
    push hl
    pop iy
    ld a, (iy + 27)
    and 0x3F
    ret z
    ld c, a
    ld e, 255
advance_bits:
    or a
    jr z, advance_go
    rra
    jr nc, advance_bits
    dec e
    jr advance_bits
advance_go:
    ld a, e
    ld (work_half), a           ; 255 less the bits of the speed
    ld de, 9
    add hl, de
    ld b, 3
advance_next:
    push bc
    ld a, (hl)
    inc hl
    ld d, (hl)
    inc hl
    push hl
    ld b, d                     ; bit 7 of B the sign of the step
    res 7, d
    ld e, c
    or a
    ld a, 255
    jr z, advance_step
    inc d
    ld a, (work_half)
advance_step:
    mul d, e
    ex de, hl
    add hl, hl
    add hl, hl
    add a, l
    ld a, h
    adc a, 0
    ld e, a
    ld a, b
    xor (iy + 2)
    rla
    jr c, advance_back
    ld a, (iy + 0)
    add a, e
    ld (iy + 0), a
    jr nc, advance_done
    inc (iy + 1)
    jr advance_done
advance_back:
    ld a, (iy + 0)
    sub e
    ld (iy + 0), a
    jr nc, advance_done
    ld a, (iy + 1)
    sub 1
    ld (iy + 1), a
    jr nc, advance_done
    xor a
    sub (iy + 0)
    ld (iy + 0), a
    ld a, 0
    sbc a, (iy + 1)
    ld (iy + 1), a
    ld a, b
    and 0x80
    ld (iy + 2), a
advance_done:
    ld de, 3
    add iy, de
    pop hl
    pop bc
    djnz advance_next
    ret

; head_t *heads_at(void)
; Keeps all but HL.
_heads_at:
    ld hl, _heads
    ret

; Work for turn_three and dot. Each pair is read as a word too, so the order
; stays.
work_x:
    defb 0
work_y:
    defb 0
work_z:
    defb 0
work_roll:
    defb 0
work_half:
    defb 0
