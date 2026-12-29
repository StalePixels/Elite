; One ship: hidden faces, light, corners, projection, clipping, filling.
;
; void ship_draw(void);
; void gun_draw(void);
;
; Fixed-point forms. A coordinate of the camera is a signed word with g_bits
; fraction bits, chosen for each ship so that all its corners stay below 16384.
; A matrix byte is 127 for 1. A biased byte is the signed one plus 128, a
; biased word plus 32768: products of biased numbers are unsigned, as MUL
; needs, and the sums that correct them are worked out once.
;
; While the geometry runs, MMU 0 has the page of the ships and MMU 1 the tables
; of the view. Before a fill they get the first two pages of the picture.
; MMU 2 and 3 have the picture all the time. The code changes itself.

SECTION BANK_16

PUBLIC _ship_draw
PUBLIC _gun_draw
PUBLIC _map_geometry
PUBLIC _map_picture
PUBLIC _g_ship
PUBLIC _g_pos
PUBLIC _g_rot
PUBLIC _g_bits
PUBLIC _g_marks
PUBLIC _g_box
PUBLIC _g_page
PUBLIC _g_target
PUBLIC _g_from
PUBLIC _g_corner
EXTERN seen
EXTERN shows
EXTERN clip_a
PUBLIC _point_place
PUBLIC _corner_place
PUBLIC frac16
PUBLIC mulhi_s

EXTERN _poly_fill
EXTERN _line_draw
EXTERN _poly_n
EXTERN _poly_xy
EXTERN _poly_colour

defc SHAPES_PAGE = 59
defc TABLES_PAGE = 63

; Page TABLES_PAGE, seen at 0x2000: for each high byte of z its shift to the
; left. The page of 256 bytes before it has 2 ^ 22 / z for z from 0x4000 in
; steps of 64.
defc SHIFTS = 0x28

; The record of a ship.
defc S_VERTS = 0                ; corners of the hull. Not used here
defc S_ALL = 1                  ; these and the corners of the marks
defc S_FACES = 2
defc S_EXTRAS = 3
defc S_VERT_AT = 4
defc S_FACE_AT = 6
defc S_EXTRA_AT = 8
defc S_SCALE = 12               ; the corners are halved this many times

; The record of a face.
defc F_N = 0
defc F_NORMAL = 1               ; 3 biased bytes
defc F_DIST = 4                 ; normal times a corner
defc F_SUM = 6                  ; 49152 - 128 * the sum of the biased normal
defc F_COLOUR = 8               ; from 16 on: the darkest of 4 shades
defc F_ID = 9
defc F_MARKS = 10
defc F_LENGTH = 11              ; of the record, with its marks
defc F_CORNERS = 12             ; F_N bytes, each 4 * vertex. Then the marks
; A mark: length of the record, corners (2 is a line), colour, distance, corners.

; In `seen`, an outcode that no corner has.
defc UNKNOWN = 255

_g_ship:    defw 0              ; its record, in SHAPES_PAGE at 0
_g_pos:     defs 6              ; x, y, z of the camera
_g_rot:     defs 9              ; rows x, y, z; each side, roof, nose. Biased
_g_bits:    defb 0              ; -2 to 7
_g_marks:   defb 0              ; a mark shows from this distance on
_g_page:    defb 0              ; first page of the picture
_g_target:  defs 6              ; the end of a shot, as a point of the camera
_g_from:    defw 0              ; where the start of the shot is
_g_box:     defb 255,255,0,0    ; x0, y0, x1, y1 of all corners that were drawn

_map_geometry:
    nextreg 0x50,SHAPES_PAGE
    nextreg 0x51,TABLES_PAGE
    ret

_map_picture:
    ld a,(_g_page)
    nextreg 0x50,a
    inc a
    nextreg 0x51,a
    ret

_ship_draw:
    push ix
    call box_reset
    call _map_geometry
    call setup
    ; no corner is known yet
    ld iy,(_g_ship)
    ld l,(iy+S_VERT_AT)
    ld h,(iy+S_VERT_AT+1)
    ld (vertex_from),hl
    ld b,(iy+S_ALL)
    ld hl,seen
    ld de,4
corner_none:
    ld (hl),UNKNOWN
    add hl,de
    djnz corner_none
    ; which faces show
    call faces_seen
    ; what is behind the hull, the hull, what is in front of it
    xor a
    call extras
    call faces_draw
    ld a,1
    call extras
    call _map_picture
    call box_save
    pop ix
    ret

box_reset:
    ld a,255
    ld (box_x0+1),a
    ld (box_y0+1),a
    xor a
    ld (box_x1+1),a
    ld (box_y1+1),a
    ret
box_save:
    ld a,(box_x0+1)
    ld (_g_box),a
    ld a,(box_y0+1)
    ld (_g_box+1),a
    ld a,(box_x1+1)
    ld (_g_box+2),a
    ld a,(box_y1+1)
    ld (_g_box+3),a
    ret

; --- What is the same for the whole ship ------------------------------------

setup:
    ; the direction to the light, turned to the ship, biased bytes
    ld hl,light
    call turn_words
    ld hl,(turned)
    call light_byte
    ld (light_0+1),a
    ld hl,(turned+2)
    call light_byte
    ld (light_1+1),a
    ld hl,(turned+4)
    call light_byte
    ld (light_2+1),a
    ld a,(light_0+1)
    ld l,a
    ld h,0
    ld a,(light_1+1)
    add hl,a
    ld a,(light_2+1)
    add hl,a
    call minus_128
    ld (light_sum+1),hl
    ; our place, seen from the ship, for face_shows
    ld hl,_g_pos
    call turn_words
    ld hl,turned
    call bias_words
    ex de,hl
    ld hl,0
    or a
    sbc hl,de
    ld (seen_sum+1),hl
    ld a,(_g_bits)
    ld b,a
    ld a,9
    sub b
    ld (seen_shift+1),a
    ; the shift of a turned corner, and half of the last bit for rounding
    ld iy,(_g_ship)
    ld a,7
    sub b
    sub (iy+S_SCALE)
    ld (vertex_shift+1),a
    ld hl,0
    or a
    jr z,setup_rows
    dec a
    ld b,a
    ld de,1
    bsla de,b
    ex de,hl
setup_rows:
    ld (rounding),hl
    ; the rows of the matrix go in the code of `vertex`
    ld hl,_g_rot
    ld a,(hl)
    ld (m_00+1),a
    inc hl
    ld a,(hl)
    ld (m_01+1),a
    inc hl
    ld a,(hl)
    ld (m_02+1),a
    call row_sum
    ld (k_0+1),hl
    ld hl,_g_rot+3
    ld a,(hl)
    ld (m_10+1),a
    inc hl
    ld a,(hl)
    ld (m_11+1),a
    inc hl
    ld a,(hl)
    ld (m_12+1),a
    call row_sum
    ld (k_1+1),hl
    ld hl,_g_rot+6
    ld a,(hl)
    ld (m_20+1),a
    inc hl
    ld a,(hl)
    ld (m_21+1),a
    inc hl
    ld a,(hl)
    ld (m_22+1),a
    call row_sum
    ld (k_2+1),hl
    ld hl,(_g_pos)
    ld (p_0+1),hl
    ld hl,(_g_pos+2)
    ld (p_1+1),hl
    ld hl,(_g_pos+4)
    ld (p_2+1),hl
    ret

; HL is the last of 3 biased bytes. HL = 49152 - 128 * their sum + rounding.
row_sum:
    ld e,(hl)
    dec hl
    ld a,(hl)
    dec hl
    ld l,(hl)
    ld h,0
    ld d,h
    add hl,de
    add hl,a
    call minus_128
    ld de,49152
    add hl,de
    ld de,(rounding)
    add hl,de
    ret

; HL = -128 * HL.
minus_128:
    ld a,h
    rra
    ld a,l
    rra
    ld h,a
    ld a,0
    rra
    ld l,a                      ; HL * 128
    ex de,hl
    ld hl,0
    or a
    sbc hl,de
    ret

; A = 128 + HL / 128.
light_byte:
    add hl,hl
    ld a,h
    add a,128
    ret

; turned = the 3 words at HL times each column of the matrix, / 256.
turn_words:
    call bias_words
    ld (half_sum),hl
    ld iy,_g_rot
    ld hl,turned
    ld b,3
turn_column:
    push bc
    push hl
    push iy
    ld a,(iy+0)
    ld (column+1),a
    ld c,a
    ld a,(iy+3)
    ld (column+2),a
    ld b,a
    ld a,(iy+6)
    ld (column+3),a
    ld l,a
    ld h,0
    ld a,b
    add hl,a
    ld a,c
    add hl,a
    call minus_128
    ld de,49152
    add hl,de
    ld de,(half_sum)
    or a
    sbc hl,de
    ld iy,column
    call dot
    pop iy
    inc iy
    ex de,hl
    pop hl
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    pop bc
    djnz turn_column
    ret

; The 3 words at HL, biased, go in the code of `dot`. HL = the sum of their halves.
bias_words:
    call bias_word
    ld (seen_0l+1),a
    ld a,d
    ld (seen_0h+1),a
    srl d
    rr e
    push de
    call bias_word
    ld (seen_1l+1),a
    ld a,d
    ld (seen_1h+1),a
    srl d
    rr e
    push de
    call bias_word
    ld (seen_2l+1),a
    ld a,d
    ld (seen_2h+1),a
    srl d
    rr e
    pop hl
    add hl,de
    pop de
    add hl,de
    ret
bias_word:
    ld e,(hl)
    inc hl
    ld a,(hl)
    inc hl
    xor 0x80
    ld d,a
    ld a,e
    ret

; --- Corners ----------------------------------------------------------------

; Tests and projects the corner with 4 times its number in A, and fills its 4
; bytes in `seen`. Changes all registers.
vertex:
    ld (vertex_seen+1),a
    call rotate
    call outcode
vertex_seen:
    ld hl,seen
    ld (hl),c
    ld a,c
    or a
    ret nz
    call project
    ld a,(vertex_seen+1)
    ld l,a
    ld h,seen / 256
    inc l
    ld (hl),e
    inc l
    ld (hl),d
    ret

; Turns and moves the corner with 4 times its number in A: to at_x, at_y, and
; at_z and HL. In the record a corner is x, y, z biased, then -128 * their sum.
rotate:
    ld e,a
    srl a
    srl a
    add a,e                     ; 5 bytes a corner
    ld hl,(vertex_from)
    add hl,a
    ld c,(hl)
    inc hl
    ld a,(hl)
    inc hl
    ld ixl,a
    ld a,(hl)
    inc hl
    ld ixh,a
    ld e,(hl)
    inc hl
    ld d,(hl)
    ld (vertex_sum),de
vertex_shift:
    ld b,0
    ld hl,(vertex_sum)
m_00:
    ld d,0
    ld e,c
    mul d,e
    add hl,de
m_01:
    ld d,0
    ld e,ixl
    mul d,e
    add hl,de
m_02:
    ld d,0
    ld e,ixh
    mul d,e
    add hl,de
k_0:
    ld de,0
    add hl,de
    ex de,hl
    bsra de,b
p_0:
    ld hl,0
    add hl,de
    ld (at_x),hl
    ld hl,(vertex_sum)
m_10:
    ld d,0
    ld e,c
    mul d,e
    add hl,de
m_11:
    ld d,0
    ld e,ixl
    mul d,e
    add hl,de
m_12:
    ld d,0
    ld e,ixh
    mul d,e
    add hl,de
k_1:
    ld de,0
    add hl,de
    ex de,hl
    bsra de,b
p_1:
    ld hl,0
    add hl,de
    ld (at_y),hl
    ld hl,(vertex_sum)
m_20:
    ld d,0
    ld e,c
    mul d,e
    add hl,de
m_21:
    ld d,0
    ld e,ixl
    mul d,e
    add hl,de
m_22:
    ld d,0
    ld e,ixh
    mul d,e
    add hl,de
k_2:
    ld de,0
    add hl,de
    ex de,hl
    bsra de,b
p_2:
    ld hl,0
    add hl,de
    ld (at_z),hl
    ret

; The sides of the view that the point at_x, at_y, HL is outside of, in C: bit 0
; right, 1 left, 2 above, 3 below. x goes to z / 2 and y to z / 4. A point
; behind us is outside of one side or two.
outcode:
    ld c,0
    sra h
    rr l
    ld b,h
    ld a,l
    ld de,(at_x)
    or a
    sbc hl,de
    jp p,outcode_1
    inc c
outcode_1:
    ld h,b
    ld l,a
    add hl,de
    bit 7,h
    jr z,outcode_2
    set 1,c
outcode_2:
    ld h,b
    ld l,a
    sra h
    rr l
    ld b,h
    ld a,l
    ld de,(at_y)
    or a
    sbc hl,de
    jp p,outcode_3
    set 2,c
outcode_3:
    ld h,b
    ld l,a
    add hl,de
    bit 7,h
    ret z
    set 3,c
    ret

; The point at_x, at_y, at_z, inside the view, on the screen: E = x, D = y. Also
; takes it in the box. z is scaled up to 0x4000 to 0x7FFF, x and y with it.
; Then 2 ^ 22 / z is a byte, from a table by the 8 bits below the first of z.
; That is right to half a pixel at the edge of the view.
project:
    ld de,(at_z)
    ld h,SHIFTS
    ld a,d
    or a
    jr z,project_near
    ld l,a
    ld b,(hl)
    jr project_scale
project_near:
    ld l,e                      ; below 256: 8 bits more, by half of it
    srl l
    ld a,(hl)
    add a,7
    ld b,a
project_scale:
    ld a,h
    bsla de,b
    ex de,hl
    add hl,hl
    add hl,hl
    ld l,h
    dec a                       ; the page of reciprocals
    ld h,a
    ld c,(hl)                   ; stays: the reciprocal. B: the shift
    ld de,(at_x)
    bit 7,d
    jr nz,project_left
    call scaled
    add a,128
    jr nc,project_x
    ld a,255
    jr project_x
project_left:
    call negate
    call scaled
    ld h,a
    ld a,128
    sub h
    jr nc,project_x
    xor a
project_x:
    ld (project_keep+1),a
    ld de,(at_y)
    bit 7,d
    jr nz,project_low
    call scaled
    ld h,a
    ld a,64
    sub h
    jr nc,project_done
    xor a
    jr project_done
project_low:
    call negate
    call scaled
    add a,64
    jp p,project_done
    ld a,127
project_done:
    ld d,a
project_keep:
    ld e,0
box_y0:
    cp 255
    jr nc,box_1
    ld (box_y0+1),a
box_1:
box_y1:
    cp 0
    jr c,box_2
    ld (box_y1+1),a
box_2:
    ld a,e
box_x0:
    cp 255
    jr nc,box_3
    ld (box_x0+1),a
box_3:
box_x1:
    cp 0
    ret c
    ld (box_x1+1),a
    ret

negate:
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
    ret

; A = DE << B times the reciprocal C, / 2 ^ 14, rounded. DE is positive. Keeps BC.
scaled:
    bsla de,b
    ld h,d
    ld d,c
    mul d,e
    ld a,d
    ld d,h
    ld e,c
    mul d,e
    add de,a
    ld hl,32
    add hl,de
    add hl,hl
    add hl,hl
    ld a,h
    ret

; --- Faces ------------------------------------------------------------------

; For each face: 0 in `shows` when it is hidden, else 1.
faces_seen:
    ld hl,shows
    ld b,16
    xor a
faces_none:
    ld (hl),a
    inc l
    djnz faces_none
    ld iy,(_g_ship)
    ld a,(iy+S_FACES)
    or a
    ret z
    ld b,a
    ld e,(iy+S_FACE_AT)
    ld d,(iy+S_FACE_AT+1)
    ld hl,visible
    ld (visible_end),hl
    push de
    pop iy
face_test:
    push bc
    call face_shows
    jr nc,face_hidden
    ld h,shows / 256
    ld a,(iy+F_ID)
    add a,shows & 255
    ld l,a
    ld (hl),1
    ld hl,(visible_end)
    push iy
    pop de
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ld (visible_end),hl
face_hidden:
    ld e,(iy+F_LENGTH)
    ld d,0
    add iy,de
    pop bc
    djnz face_test
    ret

; Carry when the face at IY points at us: the biased normal times the biased
; place of the ship, turned to it, and what corrects that.
face_shows:
seen_sum:
    ld hl,0
    call dot
    ld e,(iy+F_SUM)
    ld d,(iy+F_SUM+1)
    add hl,de
    ld e,(iy+F_DIST)
    ld d,(iy+F_DIST+1)
seen_shift:
    ld b,0
    bsra de,b
    add hl,de
    add hl,hl
    ret

; HL += the 3 biased bytes at IY + F_NORMAL times the 3 biased words in the
; code, / 256.
dot:
    ld a,(iy+F_NORMAL)
    ld d,a
seen_0l:
    ld e,0
    mul d,e
    ld c,d
    ld b,0
    add hl,bc
    ld d,a
seen_0h:
    ld e,0
    mul d,e
    add hl,de
    ld a,(iy+F_NORMAL+1)
    ld d,a
seen_1l:
    ld e,0
    mul d,e
    ld c,d
    add hl,bc
    ld d,a
seen_1h:
    ld e,0
    mul d,e
    add hl,de
    ld a,(iy+F_NORMAL+2)
    ld d,a
seen_2l:
    ld e,0
    mul d,e
    ld c,d
    add hl,bc
    ld d,a
seen_2h:
    ld e,0
    mul d,e
    add hl,de
    ret

faces_draw:
    ld iy,(_g_ship)
    ld a,(iy+S_FACES)
    or a
    ret z
    ld hl,visible
faces_next:
    ld de,(visible_end)
    or a
    sbc hl,de
    ret z
    add hl,de
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    push hl
    push de
    pop iy
    call face_draw
    pop hl
    jr faces_next

face_draw:
    call shade
    push iy
    push iy
    pop hl
    ld a,(hl)
    ld de,F_CORNERS
    add hl,de
    call primitive
    pop iy
    ld a,(iy+F_MARKS)
    or a
    ret z
    ld b,a
    ld a,(iy+F_N)
    add a,F_CORNERS
    ld e,a
    ld d,0
    add iy,de
mark_next:
    push bc
    ld a,(_g_marks)
    ld c,a
    ld a,(iy+3)
    cp c
    jr c,mark_skip
    ld a,(iy+2)
    ld (_poly_colour),a
    push iy
    push iy
    pop hl
    inc hl
    ld a,(hl)
    inc hl
    inc hl
    inc hl
    call primitive
    pop iy
mark_skip:
    ld e,(iy+0)
    ld d,0
    add iy,de
    pop bc
    djnz mark_next
    ret

; The colour of the face at IY: 4 shades by the light, from colour 16 on.
shade:
    ld a,(iy+F_COLOUR)
    cp 16
    jr c,shade_set
    ld c,a
    ld d,(iy+F_NORMAL)
light_0:
    ld e,0
    mul d,e
    ex de,hl
    ld d,(iy+F_NORMAL+1)
light_1:
    ld e,0
    mul d,e
    add hl,de
    ld d,(iy+F_NORMAL+2)
light_2:
    ld e,0
    mul d,e
    add hl,de
light_sum:
    ld de,0
    add hl,de
    ld e,(iy+F_SUM)
    ld d,(iy+F_SUM+1)
    add hl,de
    ld a,h                      ; -63 to 63
    add a,64
    cp 44
    jr c,shade_0
    cp 72
    jr c,shade_1
    cp 103
    jr c,shade_2
    inc c
shade_2:
    inc c
shade_1:
    inc c
shade_0:
    ld a,c
shade_set:
    ld (_poly_colour),a
    ret

; The spikes, barrels and fins: a record has two faces, then a face record.
; They hang on the edge between the two faces. A is 1 for those that are in
; front of the hull, because one of the two shows, and 0 for the others.
extras:
    ld (extras_side+1),a
    ld iy,(_g_ship)
    ld a,(iy+S_EXTRAS)
    or a
    ret z
    ld b,a
    ld e,(iy+S_EXTRA_AT)
    ld d,(iy+S_EXTRA_AT+1)
    push de
    pop iy
extra:
    push bc
    ld h,shows / 256
    ld a,(iy+0)
    add a,shows & 255
    ld l,a
    ld c,(hl)
    ld a,(iy+1)
    add a,shows & 255
    ld l,a
    ld a,(hl)
    or c
extras_side:
    cp 0
    ld de,2
    add iy,de
    jr nz,extra_next
    ld a,(iy+F_N)
    cp 3
    jr c,extra_line
    call face_shows
    jr nc,extra_next
extra_line:
    call shade
    push iy
    push iy
    pop hl
    ld a,(hl)
    ld de,F_CORNERS
    add hl,de
    call primitive
    pop iy
extra_next:
    ld e,(iy+F_LENGTH)
    ld d,0
    add iy,de
    pop bc
    djnz extra
    ret

; A corner that this ship has not needed before. HL is its place in `seen`, and
; A gets its outcode. Keeps all but AF.
gather_new:
    push bc
    push de
    push ix
    push iy
    push hl
    ld a,l
    call vertex
    pop hl
    pop iy
    pop ix
    pop de
    pop bc
    ld a,(hl)
    ret

; void corner_place(uint8_t vertex) __z88dk_fastcall: g_corner is that vertex of
; the last ship, for the camera.
_corner_place:
    push ix
    call _map_geometry
    ld a,l
    add a,a
    add a,a
    call rotate
    call _map_picture
    pop ix
    ret

; --- A polygon or a line from corners ---------------------------------------

; A corners, and at HL their numbers times 4. Colour in poly_colour.
primitive:
    ld (_poly_n),a
    ld iyl,a
    cp 3
    jr c,primitive_kind
    ld a,3
primitive_kind:
    ld (kind),a
    ex de,hl
    ld (corners_at),de
    ld h,seen / 256
    ld bc,_poly_xy
    ld ixl,0                    ; OR of the outcodes
gather:
    ld a,(de)
    inc de
    ld l,a
    ld a,(hl)
    cp UNKNOWN
    call z,gather_new
    inc l
    or ixl
    ld ixl,a
    ld a,(hl)
    inc l
    ld (bc),a
    inc bc
    ld a,(hl)
    ld (bc),a
    inc bc
    dec iyl
    jr nz,gather
    ld a,ixl
    or a
    jr nz,clip
paint:
    call _map_picture
    ld a,(_poly_n)
    cp 3
    jr c,paint_line
    call _poly_fill
    jp _map_geometry
paint_line:
    ld hl,(_poly_xy)
    ld de,(_poly_xy+2)
    call _line_draw
    jp _map_geometry

; Cuts the polygon by the sides in A, with the points of the camera, so nothing
; can be too large for the screen or behind us. Then projects what is left. A
; line is a polygon of 2: its two ends come first in the result.
clip:
    ld (clip_mask),a
    ; nothing to do when all corners are outside of one side
    ld a,(_poly_n)
    ld b,a
    ld de,(corners_at)
    ld h,seen / 256
    ld c,15
clip_and:
    ld a,(de)
    inc de
    ld l,a
    ld a,(hl)
    and c
    ld c,a
    djnz clip_and
    ret nz
    ; the corners again, as points of the camera
    ld a,(_poly_n)
    ld b,a
    ld hl,(corners_at)
    ld de,clip_a
clip_copy:
    ld a,(hl)
    inc hl
    push hl
    push bc
    push de
    call rotate
    pop de
    ld hl,at_x
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    pop bc
    pop hl
    djnz clip_copy
clip_go:
    ld hl,clip_mask
    srl (hl)
    ld a,0
    call c,clip_side
    ld hl,clip_mask
    srl (hl)
    ld a,1
    call c,clip_side
    ld hl,clip_mask
    srl (hl)
    ld a,2
    call c,clip_side
    ld hl,clip_mask
    srl (hl)
    ld a,3
    call c,clip_side
    ; project
    ld a,(kind)
    ld c,a
    ld a,(_poly_n)
    cp c
    ret c                       ; nothing, or less than a triangle
    ld b,a
    ld hl,clip_a
    ld (clip_from),hl
    ld hl,_poly_xy
clip_project:
    push bc
    push hl
    ld hl,(clip_from)
    ld de,at_x
    ld bc,6
    ldir
    ld (clip_from),hl
    call project
    pop hl
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    pop bc
    djnz clip_project
    ld a,(kind)
    cp 2
    jp nz,paint
    ld (_poly_n),a
    jp paint

; Cuts clip_a by side A: 0 is z / 2 - x, 1 is z / 2 + x, 2 and 3 the same with
; z / 4 and y. The side keeps what is 0 or more.
clip_side:
    ld (side+1),a
    ld a,(_poly_n)
    or a
    ret z
    ld c,a
    ; the first corner again after the last
    ld e,a
    ld d,6
    mul d,e
    ld hl,clip_a
    add hl,de
    ex de,hl
    ld hl,clip_a
    push bc
    ld bc,6
    ldir
    pop bc
    ; the distance of each corner
    ld b,c
    inc b
    ld ix,clip_a
    ld hl,dist
clip_dist:
    push hl
    ld l,(ix+4)
    ld h,(ix+5)
    sra h
    rr l
side:
    ld a,0
    ld e,(ix+0)
    ld d,(ix+1)
    bit 1,a
    jr z,side_1
    sra h
    rr l
    ld e,(ix+2)
    ld d,(ix+3)
side_1:
    rra
    jr c,side_plus
    or a
    sbc hl,de
    jr side_2
side_plus:
    add hl,de
side_2:
    ex de,hl
    pop hl
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ld a,6
    call add_ix
    djnz clip_dist
    ; keep and cut
    ld a,c
    ld (clip_left),a
    xor a
    ld (_poly_n),a
    ld de,clip_b
    ld (clip_to),de
    ld ix,clip_a
    ld iy,dist
clip_edge:
    bit 7,(iy+1)
    jr nz,clip_out
    ; the corner is inside
    push ix
    pop hl
    ld de,(clip_to)
    ld bc,6
    ldir
    ld (clip_to),de
    ld hl,_poly_n
    inc (hl)
    bit 7,(iy+3)
    jr z,clip_next
    push iy
    push ix
    ld l,(iy+0)
    ld h,(iy+1)
    ld c,(iy+2)
    ld b,(iy+3)
    push ix
    pop iy
    ld de,6
    add iy,de
    call cut                    ; from IX inside to IY outside
    pop ix
    pop iy
    jr clip_next
clip_out:
    bit 7,(iy+3)
    jr nz,clip_next
    push iy
    push ix
    ld l,(iy+2)
    ld h,(iy+3)
    ld c,(iy+0)
    ld b,(iy+1)
    push ix
    pop iy
    ld a,6
    call add_ix
    call cut
    pop ix
    pop iy
clip_next:
    ld a,6
    call add_ix
    inc iy
    inc iy
    ld hl,clip_left
    dec (hl)
    jr nz,clip_edge
    ; back to clip_a
    ld a,(_poly_n)
    or a
    ret z
    ld e,a
    ld d,6
    mul d,e
    ld b,d
    ld c,e
    ld hl,clip_b
    ld de,clip_a
    ldir
    ret

add_ix:
    add a,ixl
    ld ixl,a
    ret nc
    inc ixh
    ret

; The point where the edge from IX (distance HL, 0 or more) to IY (distance BC,
; below 0) crosses the side. Always worked out from inside to outside, so two
; faces with one edge get the same point.
cut:
    push hl
    or a
    sbc hl,bc
    ex de,hl
    pop hl
    call frac16
    ld (cut_part),bc
    ld hl,_poly_n
    inc (hl)
    ld b,3
cut_axis:
    push bc
    ld l,(iy+0)
    ld h,(iy+1)
    ld e,(ix+0)
    ld d,(ix+1)
    or a
    sbc hl,de
    ld bc,(cut_part)
    call mulhi_s
    ld e,(ix+0)
    ld d,(ix+1)
    add hl,de
    ex de,hl
    ld hl,(clip_to)
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ld (clip_to),hl
    ld a,2
    call add_ix
    inc iy
    inc iy
    pop bc
    djnz cut_axis
    ret

; BC = HL * 65536 / DE, HL below DE. Changes AF, HL.
frac16:
    ld bc,0
    ld a,16
frac_bit:
    sla c
    rl b
    add hl,hl
    jr c,frac_over
    sbc hl,de
    jr nc,frac_one
    add hl,de
    dec a
    jr nz,frac_bit
    ret
frac_over:
    or a
    sbc hl,de
frac_one:
    inc c
    dec a
    jr nz,frac_bit
    ret

; HL = HL * BC / 65536, HL signed, BC not. Changes AF, C, DE.
mulhi_s:
    bit 7,h
    jr z,mulhi
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
    call mulhi
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
    ret
mulhi:
    ld d,l
    ld e,b
    mul d,e
    push de
    ld d,h
    ld e,c
    mul d,e
    ld a,h
    pop hl
    add hl,de                   ; the two middle products, with a carry
    ld c,h
    ld d,a
    ld e,b
    mul d,e
    ex de,hl
    jr nc,mulhi_1
    inc h
mulhi_1:
    ld a,c
    add hl,a
    ret

; --- A shot from the ship that was drawn last --------------------------------

; From the 3 words at g_from to g_target, in poly_colour. The two ends are left in
; poly_xy, and poly_n is 2, or less when nothing is in view.
_gun_draw:
    push ix
    call _map_geometry
    ld hl,(_g_from)
    ld de,clip_a
    ld bc,6
    ldir
    ld hl,_g_target
    ld c,6
    ldir
    ld a,2
    ld (_poly_n),a
    ld (kind),a
    ld a,15
    ld (clip_mask),a
    call clip_go
    call _map_picture
    pop ix
    ret

; void point_place(void): g_pos on the screen, in poly_xy. poly_n is 1, or 0
; when it is not in view.
_point_place:
    push ix
    call _map_geometry
    ld hl,_g_pos
    ld de,at_x
    ld bc,6
    ldir
    ld hl,(at_z)
    call outcode
    ld a,c
    or a
    ld a,0
    jr nz,point_out
    call project
    ld (_poly_xy),de
    ld a,1
point_out:
    ld (_poly_n),a
    call _map_picture
    pop ix
    ret

half_sum:       defw 0
turned:         defs 6
column:         defs 4          ; from the second byte on
; The light comes from the left, above and behind us: x, y, z, 127 for 1.
light:          defw -58 * 256, 84 * 256, -74 * 256
rounding:       defw 0
vertex_sum:     defw 0
; The point that is worked on.
_g_corner:
at_x:           defw 0
at_y:           defw 0
at_z:           defw 0
vertex_from:    defw 0
visible_end:    defw 0
visible:        defs 34
corners_at:     defw 0
kind:           defb 0          ; 2 for a line, 3 for a polygon
clip_mask:      defb 0
clip_left:      defb 0
clip_to:        defw 0
clip_from:      defw 0
cut_part:       defw 0
dist:           defs 34
clip_b:         defs 102
