; Macros the first batch of the enemy routines (snes/game/enemies_*.s) share.
;
; An object's place and speed are word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY), reached with the slot doubled in
; Y; the original's byte arrays take the slot as it is. A routine that holds something in Y saves it with PHY
; first and puts it back with PLY, which takes N and Z (the routine puts them back from A, as the object
; routines of snes/game/objects.s do).

; Y := 2 * X, the slot doubled. A and every flag kept; Y is the caller's to save.
.macro SLOT_Y2
    php
    pha
    txa
    asl a
    tay
    pla
    plp
.endmacro
