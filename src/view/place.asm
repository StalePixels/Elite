; A place as the view needs it. m_place is x, y, z, each a signed long.
;
; void place_words(int8_t right) __z88dk_fastcall;
; uint8_t place_fit(void);
; uint16_t screen_of(uint16_t size, uint16_t z) __z88dk_callee;

SECTION BANK_16

PUBLIC _place_words
PUBLIC _place_fit
PUBLIC _screen_of
PUBLIC _m_words
EXTERN _view_thing
defc _m_place = _view_thing         ; the first of thing_t
EXTERN frac16

_m_words:       defs 6          ; result of place_words

; m_words = m_place / 2 ^ right, or * 2 ^ -right. The caller chooses right so
; that a word can hold the result.
_place_words:
    ld a,l
    push ix
    ld iy,_m_place
    ld c,a
    ld ix,_m_words
    ld b,3
word_next:
    ld l,(iy+0)
    ld h,(iy+1)
    ld e,(iy+2)
    ld a,c
    or a
    jr z,word_done
    jp m,word_left
    ld d,a
    ld a,e
word_right:
    sra a
    rr h
    rr l
    dec d
    jr nz,word_right
    jr word_done
word_left:
    neg
word_left_1:
    add hl,hl
    dec a
    jr nz,word_left_1
word_done:
    ld (ix+0),l
    ld (ix+1),h
    ld de,2
    add ix,de
    ld de,4
    add iy,de
    djnz word_next
    pop ix
    ret

; Halves m_place until all of it is below 16384. The result is in m_words, and
; L is how many times.
_place_fit:
    ld iy,_m_place
    ld l,0
fit_test:
    push iy
    ld b,3
fit_long:
    xor a                       ; bits 14 to 31 must all be the sign
    bit 7,(iy+1)
    jr z,fit_sign
    dec a
fit_sign:
    ld c,a
    xor (iy+1)
    and 0xC0
    jr nz,fit_large
    ld a,(iy+2)
    xor c
    jr nz,fit_large
    ld a,(iy+3)
    xor c
    jr nz,fit_large
    ld de,4
    add iy,de
    djnz fit_long
    pop iy
    ld a,l
    push af
    ld l,0
    call _place_words
    pop af
    ld l,a
    ret
fit_large:
    pop iy
    push iy
    ld b,3
fit_half:
    sra (iy+3)
    rr (iy+2)
    rr (iy+1)
    rr (iy+0)
    ld de,4
    add iy,de
    djnz fit_half
    pop iy
    inc l
    jr fit_test

; HL = 256 * size / z, or 2047 when that is more.
_screen_of:
    pop bc
    pop hl
    pop de
    push bc
    srl h
    rr l
    srl h
    rr l
    srl h
    rr l
    push hl
    or a
    sbc hl,de
    pop hl
    jr nc,screen_large
    call frac16
    ld h,b
    ld l,c
    ld b,5
    ex de,hl
    bsrl de,b
    ex de,hl
    ret
screen_large:
    ld hl,2047
    ret
