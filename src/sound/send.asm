; The copper plays the samples: it writes one to each DAC register on every
; second line of the picture. This code puts the next frame of samples into its
; list, from the entry that the beam comes to next. The writes are faster than the
; beam, so they never meet it again.
;
; The list has 160 entries of 8 bytes:
;   0  WAIT for line 2 * n
;   2  MOVE to 0x2D, both sides
;   4  MOVE to 0x2C, left
;   6  MOVE to 0x2E, right
; and then only HALT. A frame gets to 131 to 160 of them, by the video mode.
; The copper starts again at line 0 of each frame.
;
; A lane is the sample bytes of one of the three registers. The code for 32
; entries of a lane, 256 bytes of the list, is made once in SOUND_PAGE, without
; a loop. An entry costs about 60 cycles.

SECTION code_user

PUBLIC _send_lane
PUBLIC _send_make
PUBLIC _send_map
PUBLIC _send_from
PUBLIC _send_first
PUBLIC _send_tail

defc CODE = 0x7000              ; the second half of SOUND_PAGE, in slot 3
defc LANE_ROOM = 0x0200         ; for the code of each lane
defc SILENCE = 0x7C00
defc PARTS = 5                  ; of 32 entries

; void send_map(uint8_t page) __z88dk_fastcall
; Keeps BC, DE, HL, IX, IY.
_send_map:
    ld a,l
    nextreg 0x56,a
    inc a
    nextreg 0x57,a
    ret

; void send_lane(uint8_t lane) __z88dk_fastcall
; Writes a frame of one lane, from entry send_first on and round to it.
; Interrupts are off, SOUND_PAGE is in slot 3 and the samples are in slots 6
; and 7.
; Keeps IX and IY.
_send_lane:
    ld a,l
    ld hl,lane_sizes
    add hl,a
    ld e,(hl)
    add a,a
    add a,CODE / 256
    ld h,a
    ld l,0
    ld (send_base + 1),hl
    ld a,(_send_tail)           ; the first entry that this video mode does not
    ld d,a                      ; have is in the last part
    ld a,e
    mul d,e
    add hl,de
    ld (send_stop + 1),hl
    ld e,a
    ld a,(_send_first)
    ld c,a
    and a,31
    ld d,a
    mul d,e
    ld hl,(send_base + 1)
    add hl,de
    ld (send_jump + 1),hl
    ld (send_cut + 1),hl
    ld a,c
    swapnib
    srl a
    and a,7
    or a,0xC0                   ; the mode stays: the copper goes on
    ld (send_end + 1),a
    ld (send_part),a

    ld hl,(_send_from)
    ld de,(_send_from + 2)
    ld bc,(_send_from + 4)
    call send_run               ; from send_first to the end of its part
    push hl
send_base:
    ld hl,0
    ld (send_jump + 1),hl
    pop hl
send_loop:
    ld a,(send_part)
    inc a
    cp a,0xC0 + PARTS
    jr nz,send_same
    ld a,0xC0
send_same:
    ld (send_part),a
send_end:
    cp a,0
    jr z,send_rest
    call send_run
    jr send_loop

send_rest:                      ; and the start of that part
    nextreg 0x62,a
    push hl
send_cut:
    ld hl,0
    jr send_stopped

send_run:                       ; a = 0xC0 + part
    nextreg 0x62,a
    cp a,0xC0 + PARTS - 1
    jr nz,send_jump
    push hl
send_stop:
    ld hl,0
send_stopped:
    ld a,(hl)
    ld (hl),0xC9                ; ret, for this call only
    ex (sp),hl
    push af
    call send_jump
    pop af
    ex (sp),hl
    ld (hl),a
    pop hl
    ret

send_jump:
    jp 0

; Bytes of code for an entry of each lane.
lane_sizes:
    defb 9, 13, 15, 9, 9

SECTION BANK_32_L

; For each lane: offset of the byte in the list, bytes in front of the two
; NEXTREG, and those bytes.
lanes:
    defb 3, 2
    ld a,(hl)
    inc hl
    defb 3, 6                   ; two sums of 0x80 are 0, so add it again
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    xor a,0x80
    defb 3, 8                   ; three are 0x80
    ld a,(bc)
    inc bc
    add a,(hl)
    inc hl
    ex de,hl
    add a,(hl)
    inc hl
    ex de,hl
    defb 5, 2
    ld a,(hl)
    inc hl
    defb 7, 2
    ld a,(hl)
    inc hl

; void send_make(void)
; Interrupts are off and SOUND_PAGE is in slot 3. Writes the code of all lanes,
; the silence and the list, and starts the copper with a silent list.
; Keeps IX and IY.
_send_make:
    ld hl,lanes
    ld de,CODE
make_lane:
    push de
    ld b,(hl)                   ; the offset in the list
    inc hl
    ld a,(hl)
    inc hl
    ld (make_front + 1),a
    ld c,32 + 6                 ; more than the LDI take off it, so b stays
make_entry:
    push hl
    push bc
make_front:
    ld bc,0
    ldir
    pop bc
    ld hl,make_nextregs
    ldi                         ; nextreg 0x61, b
    ldi
    ldi
    inc c
    inc c
    inc c
    ld a,b
    ld (de),a
    inc de
    add a,8
    ld b,a
    ldi                         ; nextreg 0x60, a
    ldi
    ldi
    inc c
    inc c
    inc c
    pop hl
    dec c
    ld a,c
    cp a,6
    jr nz,make_entry
    ld a,0xC9
    ld (de),a
    ld a,(make_front + 1)
    add hl,a
    pop de
    ld a,d
    add a,LANE_ROOM / 256
    ld d,a
    cp a,CODE / 256 + 5 * LANE_ROOM / 256
    jr nz,make_lane

    ld hl,SILENCE
    ld b,160
make_silence:
    ld (hl),0x80
    inc hl
    djnz make_silence

    nextreg 0x62,0
    nextreg 0x61,0
    ld hl,0x8000                ; WAIT for line 0
    ld b,160
make_list:
    ld a,h
    nextreg 0x60,a
    ld a,l
    nextreg 0x60,a
    nextreg 0x60,0x2D
    nextreg 0x60,0x80
    nextreg 0x60,0x2C
    nextreg 0x60,0x80
    nextreg 0x60,0x2E
    nextreg 0x60,0x80
    inc hl
    inc hl
    djnz make_list
    ld b,192                    ; the other 768 bytes
make_halt:
    nextreg 0x60,0xFF
    nextreg 0x60,0xFF
    nextreg 0x60,0xFF
    nextreg 0x60,0xFF
    djnz make_halt
    nextreg 0x62,0xC0
    ret

make_nextregs:
    defb 0xED, 0x91, 0x61
    defb 0xED, 0x92, 0x60

SECTION bss_user

_send_from:
    defs 6
_send_first:
    defb 0
_send_tail:
    defb 0
send_part:
    defb 0

; send_lane in C, with the same arguments and result:
;
; void send_lane(uint8_t lane)
; {
;     static const uint8_t reg[LANES] = { 3, 3, 3, 5, 7 };
;     uint8_t n = 128 + send_tail, i = send_first, v;
;
;     do {
;         v = *(uint8_t *)send_from[0]++;
;         if (lane == 1 || lane == 2)
;             v += *(uint8_t *)send_from[1]++;
;         if (lane == 1)
;             v ^= 0x80;
;         if (lane == 2)
;             v += *(uint8_t *)send_from[2]++;
;         ZXN_NEXTREGA(0x62, 0xC0 | i >> 5);
;         ZXN_NEXTREGA(0x61, i * 8 + reg[lane]);
;         ZXN_NEXTREGA(0x60, v);
;         if (++i == n)
;             i = 0;
;     } while (i != send_first);
; }
