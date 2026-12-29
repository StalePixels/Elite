; The tables that each start a page of 256 bytes. This file must be the first of
; view.lst: the bank starts with it, at 0xC000. z80asm does not keep an ALIGN
; inside a bank when it joins the files.

SECTION BANK_16

PUBLIC reciprocal_low
PUBLIC sides
PUBLIC seen
PUBLIC shows
PUBLIC clip_a

; 65536 / n, for a number of rows n from 1 to 255, rounded down.
reciprocal_low:
    defb 255,255
    defb 0,85,0,51,170,146,0,113,153,69,85,177,73,17,0,15
    defb 56,121,204,48,162,33,170,61,216,123,36,211,136,66,0,193
    defb 135,80,28,235,188,144,102,62,24,244,209,176,144,114,85,57
    defb 30,5,236,212,189,167,146,125,105,86,68,50,33,16,0,240
    defb 224,210,195,181,168,155,142,129,117,105,94,83,72,61,51,41
    defb 31,21,12,3,250,241,232,224,216,208,200,192,185,177,170,163
    defb 156,149,143,136,130,124,118,112,106,100,94,89,83,78,73,67
    defb 62,57,52,48,43,38,34,29,25,20,16,12,8,4,0,252
    defb 248,244,240,236,233,229,225,222,218,215,212,208,205,202,199,195
    defb 192,189,186,183,180,178,175,172,169,166,164,161,158,156,153,151
    defb 148,146,143,141,138,136,134,131,129,127,125,122,120,118,116,114
    defb 112,110,108,106,104,102,100,98,96,94,92,90,88,87,85,83
    defb 81,80,78,76,74,73,71,70,68,66,65,63,62,60,59,57
    defb 56,54,53,51,50,48,47,46,44,43,41,40,39,37,36,35
    defb 33,32,31,30,28,27,26,25,24,22,21,20,19,18,17,15
    defb 14,13,12,11,10,9,8,7,6,5,4,3,2,1
reciprocal_high:
    defb 255,255
    defb 128,85,64,51,42,36,32,28,25,23,21,19,18,17,16,15
    defb 14,13,12,12,11,11,10,10,9,9,9,8,8,8,8,7
    defb 7,7,7,6,6,6,6,6,6,5,5,5,5,5,5,5
    defb 5,5,4,4,4,4,4,4,4,4,4,4,4,4,4,3
    defb 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3
    defb 3,3,3,3,2,2,2,2,2,2,2,2,2,2,2,2
    defb 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2
    defb 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1
    defb 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
    defb 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
    defb 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
    defb 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
    defb 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
    defb 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
    defb 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
    defb 1,1,1,1,1,1,1,1,1,1,1,1,1,1
; geom.asm: 32 corners, 4 bytes: outcode, x and y on the screen. Then a byte for
; each face. The two are in one page. The rest of it has 18 points of 6 bytes.
seen:
    defs 128
shows:
    defs 20
clip_a:
    defs 108

; poly.asm: the left and the right end of each row, 2 bytes a row, twice: a
; disc needs those of the disc inside it too. After the last row that is used
; there is an end mark, so one more row.
sides:
    defs 256
sides_inner:
    defs 258
