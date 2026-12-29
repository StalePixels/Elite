; The filled polygon.
;
; The view is rows 0 to 127 of Layer 2 in 256x192 mode. While it is drawn, the
; four 8K pages of the hidden buffer that hold those rows are in MMU slots 0 to
; 3. So the pixel at column x of row y is at address y * 256 + x, and no page
; changes during a fill. The caller maps the pages (view_open) and sends the
; fixed part of the DMA program (poly_begin) once for each picture. This code,
; its tables and the stack are above 0x8000.
;
; void poly_begin(void);
; void poly_fill(void);
;
; poly_fill draws one convex polygon:
;   poly_n       corners, 3 to 16
;   poly_xy      x and y of each corner, clockwise on the screen, y up to 127
;   poly_colour  the Layer 2 index
;
; Clockwise, an edge that goes down is on the right side and an edge that goes
; up is on the left. Each edge writes its x for every row it crosses to `sides`.
; The rows are then filled from left to right end. A row where the ends have
; crossed, in a face seen almost from its edge, is empty.

SECTION BANK_16

PUBLIC _poly_begin
PUBLIC _poly_fill
PUBLIC _poly_n
PUBLIC _poly_xy
PUBLIC _poly_colour
PUBLIC _line_draw
PUBLIC _line_xy
PUBLIC _boxes_clear
PUBLIC _box_list
PUBLIC _box_count
PUBLIC _disc_edges
PUBLIC _disc_rows
PUBLIC _disc_ring
PUBLIC _disc_page
PUBLIC _disc_x
PUBLIC _disc_top
PUBLIC _disc_up
PUBLIC _disc_down
PUBLIC _disc_up_dy
PUBLIC _disc_down_dy
PUBLIC _disc_near
PUBLIC _disc_far
PUBLIC _disc_r
PUBLIC _disc_first
PUBLIC _disc_last
EXTERN reciprocal_low
EXTERN sides

defc DMA = 0x6B

; A row at least this long goes by DMA. Below it the writes of the CPU take
; less time than the bytes that start a transfer.
defc DMA_FROM = 8

; The start of a DMA program for a row: WR0, from B to A, with the address of A
; and the low byte of the length after it. Then load and go.
defc DMA_ROW = 0x39
defc DMA_LOAD = 0xCF
defc DMA_GO = 0x87

; Sends what is the same for each row: port B is the colour, fixed, and port A
; counts up, both with 2 cycles for a byte. Also finds out if interrupts are
; on, for `rows`. Keeps IX and IY.
_poly_begin:
    ld hl,dma_fixed
    ld bc,(dma_fixed_end - dma_fixed) * 256 + DMA
    otir
    ld c,0xFB                   ; ei
    ld a,i
    jp pe,begin_on
    ld a,i                      ; an interrupt in the first one gives a false 0
    jp pe,begin_on
    ld c,0                      ; nop
begin_on:
    ld a,c
    ld (rows_ei),a
    ret

dma_fixed:
    defb 0x83                   ; disable
    defb 0x79                   ; WR0: B to A, address of A, length
    defw 0
    defw 1
    defb 0x54, 0x02             ; WR1: A is memory, counts up, 2 cycles
    defb 0x60, 0x02             ; WR2: B is memory, fixed, 2 cycles
    defb 0xAD                   ; WR4: continuous, the address of B
    defw _poly_colour
    defb 0x82                   ; WR5: stop at the end
dma_fixed_end:

; Changes all registers but IX.
_poly_fill:
    push ix
    ; The first corner again after the last, so that each edge is two corners
    ; in a row.
    ld a,(_poly_n)
    ld ixl,a
    ld hl,_poly_xy
    ld e,(hl)
    inc hl
    ld d,(hl)
    dec hl
    add a,a
    add hl,a
    ld (hl),e
    inc hl
    ld (hl),d
    ld iy,0x00FF                ; IYH the last row, IYL the first
    ld hl,_poly_xy
edge:
    ld c,(hl)                   ; from (C, B) to (E, D)
    inc hl
    ld b,(hl)
    inc hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    dec hl
    ld a,b
    cp iyl
    jr nc,edge_low
    ld iyl,a
edge_low:
    cp iyh
    jr c,edge_high
    ld iyh,a
edge_high:
    ld a,d
    sub b
    jr z,edge_next              ; along a row: the edges beside it have its ends
    push hl
    jr c,edge_up
    ld ixh,1                    ; the right end is the second byte of a row
    jr edge_walk
edge_up:
    neg
    ex de,hl                    ; walk it from its upper corner
    ld d,b
    ld e,c
    ld b,h
    ld c,l
    ld ixh,0
edge_walk:
    call walk
    pop hl
edge_next:
    dec ixl
    jr nz,edge
    ld a,iyl
    cp iyh
    call z,flat
    call rows
    pop ix
    ret

; All corners are in one row: its ends are the smallest and the largest x.
flat:
    ld a,(_poly_n)
    ld b,a
    ld hl,_poly_xy
    ld de,0x00FF                ; D the largest, E the smallest
flat_corner:
    ld a,(hl)
    inc hl
    inc hl
    cp e
    jr nc,flat_1
    ld e,a
flat_1:
    cp d
    jr c,flat_2
    ld d,a
flat_2:
    djnz flat_corner
    ld a,iyl
    add a,a
    ld l,a
    ld h,sides / 256
    ld (hl),e
    inc l
    ld (hl),d
    ret

; One edge from (C, B) down to (E, D), A = D - B rows. IXH is 0 for the left
; end of the rows and 1 for the right one.
walk:
    ld h,a
    ld a,d
    add a,a
    add a,ixh
    ld l,a
    ld a,h
    ld h,sides / 256
    ld (hl),e                   ; the last row has the corner itself
    ld l,a
    ld a,b
    add a,a
    add a,ixh
    ld b,l                      ; the number of rows
    ld l,a
    push hl                     ; where the first row goes
    ld h,reciprocal_low / 256
    ld l,b
    ld a,e
    sub c
    jr z,walk_straight
    jr c,walk_left
    ld e,(hl)                   ; DE = A * reciprocal / 256
    ld d,a
    mul d,e
    ld e,d
    inc h
    ld l,(hl)
    ld h,a
    ld a,e
    ld d,h
    ld e,l
    mul d,e
    add de,a
    jr walk_go
walk_left:
    neg
    ld e,(hl)
    ld d,a
    mul d,e
    ld e,d
    inc h
    ld l,(hl)
    ld h,a
    ld a,e
    ld d,h
    ld e,l
    mul d,e
    add de,a
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
    jr walk_go
walk_straight:
    ld de,0
walk_go:
    ld h,c                      ; the x in 8.8, from the middle of the pixel
    ld l,0x80
    ld a,b
    pop bc                      ; BC: the table, at the first row
    srl a
    jr nc,walk_even
    ex af,af'
    ld a,h
    ld (bc),a
    inc c
    inc c
    add hl,de
    ex af,af'
walk_even:
    srl a
    jr nc,walk_fours
    ex af,af'
    ld a,h
    ld (bc),a
    inc c
    inc c
    add hl,de
    ld a,h
    ld (bc),a
    inc c
    inc c
    add hl,de
    ex af,af'
walk_fours:
    or a
    ret z
    ld ixh,a
walk_loop:
REPT 4
    ld a,h
    ld (bc),a
    inc c
    inc c
    add hl,de
ENDR
    dec ixh
    jp nz,walk_loop
    ret

; Fills rows IYL to IYH of `sides`. A row costs more time than 20 pixels of it,
; so each instruction of the loop counts: the ends come with POP, the end of
; the table is a row from 255 to 0, and the registers have the bytes for the
; DMA. While the stack pointer is in the table interrupts are off. The sound
; needs them in time, so it goes in parts of ROWS_PART rows: 0.7 ms for the
; widest ones. Hardware IM2 keeps an interrupt until then.
; B = DMA_ROW, C = the port, L = DMA_LOAD, H = the row.
defc ROWS_PART = 12

rows:
    ld a,(_poly_colour)
    ld (short_colour+1),a
rows_part:
    ld a,iyl
    ld e,a
    add a,ROWS_PART - 1
    cp iyh
    jr c,rows_not_last
    ld a,iyh
rows_not_last:
    ld (rows_end+1),a
    add a,a
    ld l,a
    ld h,sides / 256
    inc hl
    inc hl
    ld (rows_kept+1),hl
    ld a,(hl)                   ; the end mark is where the next part begins
    ld (hl),255
    inc hl
    ld d,(hl)
    ld (hl),0
    ld h,d
    ld l,a
    ld (rows_word+1),hl
    ld (rows_sp+1),sp
    ld a,e
    add a,a
    ld l,a
    ld h,sides / 256
    di
    ld sp,hl
    ld h,e
    ld bc,DMA_ROW * 256 + DMA
    ld l,DMA_LOAD
row:
    pop de                      ; E the left end, D the right end
    ld a,d
    sub e
    jr c,row_crossed
    cp DMA_FROM - 1
    jr c,row_short
    inc a
    jr z,row_whole
row_dma:
    out (c),b
    out (c),e
    out (c),h
    out (c),a
    out (c),l
    ld a,DMA_GO
    out (DMA),a
    inc h
    jp row
row_crossed:
    inc h
    ld a,e
    inc a
    jr nz,row
    or d
    jr nz,row
rows_sp:
    ld sp,0
rows_ei:
    ei
rows_word:
    ld de,0
rows_kept:
    ld hl,0
    ld (hl),e
    inc hl
    ld (hl),d
rows_end:
    ld a,0
    cp iyh
    ret z
    inc a
    ld iyl,a
    jr rows_part
row_whole:
    ld a,(_poly_colour)         ; all 256 columns: a length of 0 is not empty
    ld l,0
    ld (hl),a
    ld l,DMA_LOAD
    inc e
    ld a,255
    jr row_dma
row_short:
    cpl                         ; skip the writes that this row does not need
    add a,DMA_FROM - 1
    add a,a
    ld (short_jump+1),a
    ld l,e
short_colour:
    ld a,0
short_jump:
    jr short_writes
short_writes:
REPT DMA_FROM - 2
    ld (hl),a
    inc l
ENDR
    ld (hl),a
    ld l,DMA_LOAD
    inc h
    jp row

; void line_draw(void): from L, H to E, D (x, y) in poly_colour, both ends too.
; void line_xy(void): the first two points of poly_xy.
; Keeps IX and IY.
_line_xy:
    ld hl,(_poly_xy)
    ld de,(_poly_xy+2)
_line_draw:
    ld a,d
    sub h
    jr nc,line_down             ; always walked down
    ex de,hl
    neg
line_down:
    ld b,a                      ; rows
    ld a,0x2C                   ; inc l
    ld (line_side+1),a
    ld a,e
    sub l
    jr nc,line_right
    neg
    push af
    ld a,0x2D                   ; dec l
    ld (line_side+1),a
    pop af
line_right:
    ld c,a                      ; columns
line_side:
    ld e,0
    cp b
    jr c,line_steep
    ld a,e                      ; along x, and down now and then
    ld (line_major),a
    ld a,0x24                   ; inc h
    ld (line_minor),a
    ld a,b
    ld b,c
    jr line_step
line_steep:
    ld a,e
    ld (line_minor),a
    ld a,0x24
    ld (line_major),a
    ld a,c
line_step:                      ; A of the short way in B of the long way
    push bc
    push hl
    ld c,a
    ld h,(reciprocal_low / 256) & 0xFF
    ld l,b
    ld e,(hl)
    inc h
    ld b,(hl)
    ld d,c
    mul d,e
    ex de,hl
    ld d,b
    ld e,c
    mul d,e
    ld a,e
    add a,h
    ld h,a
    or l
    jr nz,line_ready
    or c
    jr z,line_ready
    ld hl,0xFFFF                ; the diagonal
line_ready:
    push hl
    exx
    pop de
    ld hl,0x8000
    exx
    pop hl
    pop bc
    inc b
    ld a,(_poly_colour)
line_loop:
    ld (hl),a
line_major:
    inc h
    exx
    add hl,de
    exx
    jr nc,line_same
line_minor:
    inc l
line_same:
    djnz line_loop
    ret

; void boxes_clear(void): fills box_count boxes at box_list with poly_colour.
; A box is x0, y0, x1, y1, all in it. Full rows go in blocks of 8, so that an
; interrupt does not wait long. Keeps IX.
_boxes_clear:
    ld a,(_box_count)
    or a
    ret z
    ld iy,(_box_list)
box_next:
    push af
    ld l,(iy+0)
    ld h,(iy+1)
    ld a,(iy+3)
    sub h
    inc a
    ld b,a
    ld a,(iy+2)
    sub l
    inc a
    ld c,DMA
    jr z,box_block
    ld e,a
    ld d,DMA_ROW
box_row:
    out (c),d
    out (c),l
    out (c),h
    out (c),e
    ld a,DMA_LOAD
    out (DMA),a
    ld a,DMA_GO
    out (DMA),a
    inc h
    djnz box_row
box_done:
    ld de,4
    add iy,de
    pop af
    dec a
    jr nz,box_next
    ret
box_block:
    ld d,8
    ld a,b
    cp d
    jr nc,box_block_go
    ld d,b
box_block_go:
    ld a,0x79                   ; WR0: the address, both bytes of the length
    out (DMA),a
    out (c),l
    out (c),h
    xor a
    out (DMA),a
    out (c),d
    ld a,DMA_LOAD
    out (DMA),a
    ld a,DMA_GO
    out (DMA),a
    ld a,h
    add a,d
    ld h,a
    ld a,b
    sub d
    ld b,a
    jr nz,box_block
    ld a,0x41                   ; the high byte stays 0 for all others
    out (DMA),a
    xor a
    out (DMA),a
    jr box_done

; Discs. A picture of several, each inside the one before, is made from the
; outside: the edges of a disc, then those of the next one in the other table,
; then the ring between them. So no pixel is written twice.
;
; void disc_edges(void): the ends of the rows of a circle, cut by the view, in
;   the table disc_page (0 or 1). Centre disc_x (signed word), radius disc_r
;   from 1 to 511. A row outside of the view is empty: from 255 to 1. The caller
;   says which rows it has: disc_up rows from disc_top on that go down to the
;   centre, then disc_down rows from it. dy is the distance of a row from the
;   centre: disc_near and disc_far are the smallest and the largest,
;   disc_up_dy and disc_down_dy those of the first row of each part, less
;   disc_near. disc_far - disc_near is below 128.
; void disc_rows(void): fills rows disc_first to disc_last of table 0.
; void disc_ring(void): fills table 0 without what is in table 1, for the same
;   rows, and makes table 1 the new table 0.
;
; With d = r * r + r - dy * dy - w * w, the half width w of a row is the
; largest that keeps d at 0 or more.
_disc_edges:
    push ix
    ld a,(_disc_page)
    add a,sides / 256
    ld (disc_page+1),a
    ld h,a
    ld a,(_disc_first)
    ld c,a
    add a,a
    ld l,a
    ld a,(_disc_last)
    sub c
    inc a
    ld b,a
    ld de,255 + 256             ; E = 255, D = 1: an empty row
disc_none:
    ld (hl),e
    inc l
    ld (hl),d
    inc l
    djnz disc_none
    ; the half widths
    ld hl,(_disc_near)
    ld de,(_disc_far)
    ex de,hl
    or a
    sbc hl,de
    ld a,l
    inc a
    ld ixl,a                    ; how many are kept
    ld (disc_skip),de
    ld bc,(_disc_r)             ; w
    ld h,b
    ld l,c                      ; d
    ld de,0                     ; dy
    ld iy,widths
disc_before:
    push hl
    ld hl,(disc_skip)
    ld a,h
    or l
    jr z,disc_keep
    dec hl
    ld (disc_skip),hl
    pop hl
    call disc_next
    jr disc_before
disc_keep:
    pop hl
disc_loop:
    call disc_shrink
    ld (iy+0),c
    ld (iy+1),b
    inc iy
    inc iy
    call disc_step
    dec ixl
    jr nz,disc_loop
    ; the rows
    ld a,(_disc_x)
    ld (disc_l_low+1),a
    ld (disc_r_low+1),a
    ld a,(_disc_x+1)
    ld (disc_l_high+1),a
    ld (disc_r_high+1),a
    ld a,(_disc_top)
    add a,a
    ld e,a
disc_page:
    ld d,0
    ld a,(_disc_up)
    or a
    jr z,disc_lower
    ld ixl,a
    ld a,(_disc_up_dy)
    ld hl,widths
    add hl,a
    add hl,a
    ld a,0x2B                   ; dec hl
    call disc_put
disc_lower:
    ld a,(_disc_down)
    or a
    jr z,disc_end
    ld ixl,a
    ld a,(_disc_down_dy)
    ld hl,widths
    add hl,a
    add hl,a
    ld a,0x23                   ; inc hl
    call disc_put
disc_end:
    pop ix
    ret

disc_next:
    call disc_shrink
disc_step:
    or a
    sbc hl,de
    or a
    sbc hl,de
    dec hl
    inc de
    ret
disc_shrink:
    bit 7,h
    ret z
    add hl,bc
    add hl,bc
    dec hl
    dec bc
    jr disc_shrink

; IXL rows from DE on, with half widths from HL on. A is the code of INC HL
; or DEC HL, for the way to the next width. Changes AF, BC, DE, HL.
disc_put:
    ld (disc_way_1),a
    ld (disc_way_2),a
disc_put_row:
    ld c,(hl)
    inc hl
    ld b,(hl)
    dec hl
disc_way_1:
    inc hl
disc_way_2:
    inc hl
disc_l_low:
    ld a,0
    sub c
    ld (de),a
disc_l_high:
    ld a,0
    sbc a,b
    jr z,disc_l_in
    jp p,disc_out               ; to the right of the view
    xor a
    ld (de),a
disc_l_in:
    inc e
disc_r_low:
    ld a,0
    add a,c
    ld (de),a
disc_r_high:
    ld a,0
    adc a,b
    jr z,disc_r_in
    jp m,disc_out_right         ; to the left
    ld a,255
    ld (de),a
disc_r_in:
    inc e
    dec ixl
    jr nz,disc_put_row
    ret
disc_out_right:
    dec e
disc_out:
    ld a,255
    ld (de),a
    inc e
    ld a,1
    ld (de),a
    jr disc_r_in

_disc_rows:
    push ix
    ld a,(_disc_first)
    ld iyl,a
    ld a,(_disc_last)
    ld iyh,a
    call rows
    pop ix
    ret

_disc_ring:
    ld a,(_poly_colour)
    ld (span_colour+1),a
    ld a,(_disc_first)
    ld h,a
    ld a,(_disc_last)
    sub h
    inc a
    ld b,a
    ld c,DMA
    ld a,h
    add a,a
    ld e,a
ring_row:
    ld d,sides / 256
    ld a,(de)
    ld l,a                      ; from the outer left end
    inc d
    ld a,(de)
    cp 255
    jr z,ring_all               ; nothing inside
    sub l
    jr c,ring_right             ; rounding can put it 1 outside
    call nz,span                ; to the inner one
ring_right:
    inc e
    ld a,(de)                   ; from the inner right end
    ld l,a
    dec d
    ld a,(de)
    sub l
    jr c,ring_next
    jr z,ring_next
    inc l
    call span
ring_next:
    ; the inner row becomes the outer one
    inc d
    ld a,(de)
    dec d
    ld (de),a
    dec e
    inc d
    ld a,(de)
    dec d
    ld (de),a
    inc e
    inc e
    inc h
    djnz ring_row
    ret
ring_all:
    dec d
    inc e
    ld a,(de)
    sub l
    jr c,ring_next              ; the outer row is empty too
    inc a
    jr nz,ring_part
    ld a,(_poly_colour)         ; 256 columns
    ld (hl),a
    inc l
    ld a,255
ring_part:
    call span
    jr ring_next

; A pixels from (L, H) on, 1 to 255. C is the port. Changes AF, L.
span:
    cp DMA_FROM
    jr c,span_short
    ld (span_length+1),a
    ld a,DMA_ROW
    out (DMA),a
    out (c),l
    out (c),h
span_length:
    ld a,0
    out (DMA),a
    ld a,DMA_LOAD
    out (DMA),a
    ld a,DMA_GO
    out (DMA),a
    ret
span_short:
    push bc
    ld b,a
span_colour:
    ld a,0
span_loop:
    ld (hl),a
    inc l
    djnz span_loop
    pop bc
    ret

_disc_x:        defw 0
_disc_r:        defw 0
_disc_first:    defb 0
_disc_last:     defb 0
_disc_page:     defb 0
_disc_top:      defb 0
_disc_up:       defb 0
_disc_down:     defb 0
_disc_up_dy:    defb 0
_disc_down_dy:  defb 0
_disc_near:     defw 0
_disc_far:      defw 0
disc_skip:      defw 0
widths:         defs 258
_box_list:      defw 0
_box_count:     defb 0
_poly_n:        defb 0
_poly_colour:   defb 0
_poly_xy:       defs 36
