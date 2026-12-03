; The object sensing routines Stage 0 runs: asm/rondo/object/sensing.s converted for the SA-1. Conventions:
; snes/game/player_input.s's head; macros: snes/game/slot.inc.

.p816
.include "state.inc"
.include "slot.inc"

.export ApplyGravityUnlimited, ApplyGravity, ProbeTerrain, ProbeFloorRead, ProbeFloorHit, ProbeWalls
.export ProbeTerrainAlt, ProbeTerrainFrontColumn, LookUpTerrainBelow, LookUpTerrainBelowAlt
.export DistanceXToPlayer, DistanceYToPlayer, SideOfPlayer, MoveAndLand
.export StopOnLanding, StopOnLandingNoMove, StopOnLandingFrontColumn

.segment "CODE"
.a8
.i8

; @disc bytes WallPushTable 6A:62C3 8

; LDA_HI: the high byte of the word `array` of the slot X, read as the whole word (X doubled, put back): A the high byte
; (the original's `lda array_HI,x`), N and Z from it; C, V and D kept (the PHP/PLP pair), X and Y kept. B holds the low byte.
.macro LDA_HI array
    php
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda array,x
    sep #$20
.a8
    plx
    plp
    xba
.endmacro

; SLOT2XK: X the slot doubled, the old X on the stack; A and every flag kept (XKEEP puts X back, A and flags kept).
.macro SLOT2XK
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
.endmacro

; @original ApplyGravityUnlimited 6A:63F6
; WHAT IT DOES: Adds $38/256 pixel a frame to an object's Y speed, whatever it is.
; HOW: OBJ_VY plus $0038 as one 16-bit add (the 8.8 add with its carry into the high byte); the slot doubled in X, X
; kept on the stack and put back with the flags as the add left them. C, V, N and Z are the word add's (the original's
; are the low byte's add; nothing reads them: ApplyGravity's callers load next or clear the carry, and the probe lookups
; clear it before they add).
; Entry: X object. Exit: A the new low byte. X and Y kept.
ApplyGravityUnlimited:
.a8
.i8
    SLOT2X
    rep #$20
.a16
    clc
    lda OBJ_VY,x
    adc #$0038
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    rts

; @original ProbeTerrain 6A:61BC
; WHAT IT DOES: Asks what terrain an object touches, and on request acts on it. Bit 0 asks about the floor, bit 3
; lifts the object out of it; bit 1 asks about walls, bit 5 pushes the object out. The answer has bit 0 for
; floor, bit 1 for wall, bit 4 for deadly ground, which also throws the object.
; HOW: The overlay's lookup fills TileHit and the depths; ProbeFloorRead reads the floor, the wall half is
; ProbeWalls. Runs on into ProbeFloorRead.
; Entry: A request, X object, Y column, zProduct1 probe height, C in (it reaches the overlay's lookup unchanged).
; Exit: A answer, N and Z from it; Y, C and V as the path left them. Clobbers zTemp00, zTemp12, zProduct0.
ProbeTerrain:
.a8
.i8
    stz <zProduct0
    sta <zTemp12
    and #$01
    beq ProbeWalls
    lda <SpriteFlipMask
    jsr LookUpTerrainBelow

; @original ProbeFloorRead 6A:61C9
; WHAT IT DOES: After a floor lookup: reads the three columns it filled; deadly ground in any of them throws the
; object up at a fixed speed and sets the answer's spikes bit; otherwise the first column with a solid top is the
; floor (ProbeFloorHit). Then the wall half.
; HOW: The three attributes ORed are tested for the deadly bit; a loop looks for $21 in them. The speeds' words
; are set by the slot doubled in X, put back with the flags (C is the lookup's): OBJ_VX cleared and OBJ_VY set to $0040 as words.
; Entry: X object, C in (what the lookup left). Exit: as ProbeWalls.
ProbeFloorRead:
.a8
.i8
    lda TileHit
    ora TileHit+1
    ora TileHit+2
    and #$10
    beq ProbeFloorRead_at0
ProbeFloorRead_at2:
    php
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    stz OBJ_VX,x
    lda #$0040
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    plp
    lda <zProduct0
    ora #$10
    sta <zProduct0
    bra ProbeWalls
ProbeFloorRead_at0:
    ldy #$00
ProbeFloorRead_at1:
    lda TileHit,y
    and #$21
    bne ProbeFloorHit
    iny
    cpy #$03
    bcc ProbeFloorRead_at1
    bra ProbeWalls

; @original ProbeFloorHit 6A:61FB
; WHAT IT DOES: Standing on a floor in the column in Y: sets the answer's floor bit and, when the request asks,
; lifts the object onto it by the column's depth (a signed byte). Then the wall half.
; HOW: The depth byte sign-extended to 16 bits (the original's sign byte, which it kept in zTemp00: that scratch byte is no
; longer written, the callers' lookups write it afresh), then one 16-bit subtract from OBJ_Y (C, V, N as the original's).
; X is doubled for OBJ_Y and put back (PLX leaves C).
; Entry: X object, Y floor column, C in. Exit: as ProbeWalls.
ProbeFloorHit:
.a8
.i8
    lda <zProduct0
    ora #$01
    sta <zProduct0
    lda <zTemp12
    and #$08
    beq ProbeWalls
    phx
    txa
    asl a
    tax
    lda TileDepthY,y
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc @depth_pos
    ora #$FF00                  ; the depth, sign-extended
@depth_pos:
.a16
    pha
    lda OBJ_Y,x
    sec
    sbc 1,s
    sta OBJ_Y,x
    pla
    sep #$20
.a8
    plx

; @original ProbeWalls 6A:6225
; WHAT IT DOES: The wall half of a probe, and its end: when the request asks about walls, looks the terrain up a row
; lower, reads the two columns on the side the object is moving to and, if one is solid, sets the answer's wall
; bit and, when asked, pushes the object out of the wall.
; HOW: The request is in zTemp12, the probe height in zProduct1; the answer in zProduct0 is the result. The
; object's words by X doubled (LDA_HI reads the speed word for its sign, a bracket for the pushes: OBJ_X plus the unsigned push
; byte, or minus the unsigned depth, one 16-bit add or subtract; the push's C is the word add's, nothing reads it).
; Entry: X object, Y column, C in (kept to the lookup). Exit: A the answer, N and Z from it; Y, C and V as the
; path left them.
ProbeWalls:
.a8
.i8
    lda <zTemp12
    and #$02
    beq ProbeWalls_at0
    lda <SpriteFlipMask
    inc a
    jsr LookUpTerrainBelow
    ldy #$00
    LDA_HI OBJ_VX
    bmi ProbeWalls_at1
    ldy #$02
ProbeWalls_at1:
    lda TileHit,y
    and #$02
    bne ProbeWalls_at2
    iny
    lda TileHit,y
    and #$02
    beq ProbeWalls_at0
ProbeWalls_at2:
    lda <zProduct0
    ora #$02
    sta <zProduct0
    lda <zTemp12
    and #$20
    beq ProbeWalls_at0
    cpy #$02
    bcs ProbeWalls_at3
    lda TileDepthX,y
    tay
    phx
    txa
    asl a
    tax
    lda WallPushTable,y
    rep #$20
.a16
    and #$00FF
    clc
    adc OBJ_X,x
    sta OBJ_X,x
    sep #$20
.a8
    plx
    bra ProbeWalls_at0
ProbeWalls_at3:
    phx
    txa
    asl a
    tax
    lda TileDepthX,y
    rep #$20
.a16
    and #$00FF
    pha
    lda OBJ_X,x
    sec
    sbc 1,s
    sta OBJ_X,x
    pla
    sep #$20
.a8
    plx
ProbeWalls_at0:
    lda <zProduct0
    rts

; @original ProbeTerrainAlt 6A:6282
; WHAT IT DOES: ProbeTerrain, using the overlay's second lookup for the floor.
; HOW: As ProbeTerrain; it jumps into ProbeFloorRead after the lookup.
; Entry and exit: as ProbeTerrain.
ProbeTerrainAlt:
.a8
.i8
    stz <zProduct0
    sta <zTemp12
    and #$01
    bne ProbeTerrainAlt_at0
    jmp ProbeWalls
ProbeTerrainAlt_at0:
    lda <SpriteFlipMask
    jsr LookUpTerrainBelowAlt
    jmp ProbeFloorRead

; @original ProbeTerrainFrontColumn 6A:6295
; WHAT IT DOES: ProbeTerrainAlt looking at the first column only.
; HOW: The overlay's second lookup, then one column of TileHit: deadly throws; any floor bit is floor (ProbeFloorHit
; with column 0).
; Entry and exit: as ProbeTerrain.
ProbeTerrainFrontColumn:
.a8
.i8
    stz <zProduct0
    sta <zTemp12
    and #$01
    bne ProbeTerrainFrontColumn_at0
    jmp ProbeWalls
ProbeTerrainFrontColumn_at0:
    lda <SpriteFlipMask
    jsr LookUpTerrainBelowAlt
    lda TileHit
    and #$10
    beq ProbeTerrainFrontColumn_at1
    jmp ProbeFloorRead_at2
ProbeTerrainFrontColumn_at1:
    ldy #$00
    lda TileHit
    and #$01
    beq ProbeTerrainFrontColumn_at2
    jmp ProbeFloorHit
ProbeTerrainFrontColumn_at2:
    jmp ProbeWalls

; @original LookUpTerrainBelow 6A:62BD
; WHAT IT DOES: Reads the terrain around an object through the stage overlay's first terrain lookup, which leaves
; its answer in TileHit.
; HOW: Jumps to the overlay's vector.
; Entry: A probe height, X object. Exit: as the overlay leaves it.
LookUpTerrainBelow:
.a8
.i8
    JUMP OverlayTerrainLookup

; @original LookUpTerrainBelowAlt 6A:62C0
; WHAT IT DOES: Reads the terrain around an object through the stage overlay's second terrain lookup, which leaves
; its answer in TileHit.
; HOW: Jumps to the overlay's vector.
; Entry: A probe height, X object. Exit: as the overlay leaves it.
LookUpTerrainBelowAlt:
.a8
.i8
    JUMP OverlayTerrainLookupAlt

; @original DistanceXToPlayer 6A:62CB
; WHAT IT DOES: Gives how far an object is from the player along X, in pixels, as a byte: $FF when either lies past
; the first 256 pixels.
; HOW: The high bytes ORed must be zero; then the absolute low difference.
; Entry: X object. Exit: A distance, N and Z from it, C 1 if the object is the further along, V from the subtract;
; when $FF, N 1, Z 0, C and V kept. X and Y kept.
DistanceXToPlayer:
.a8
.i8
    SLOT2XK
    rep #$20
.a16
    lda OBJ_X,x
    ora OBJ_X
    and #$FF00                  ; the two high bytes ORed
    sep #$20
.a8
    bne DistanceXToPlayer_at0
    lda OBJ_X,x                 ; the low bytes' unsigned difference stays a byte subtract (C, V, N, Z are its, as the Exit says)
    sec
    sbc OBJ_X
    bcs DistanceXToPlayer_at1
    eor #$FF
    inc a
DistanceXToPlayer_at1:
    XKEEP
    rts
DistanceXToPlayer_at0:
    lda #$FF
    XKEEP
    rts

; @original DistanceYToPlayer 6A:62E3
; WHAT IT DOES: Gives how far an object is from the player along Y, as DistanceXToPlayer does along X.
; HOW: The same, on the Y position.
; Entry: X object. Exit: as DistanceXToPlayer.
DistanceYToPlayer:
.a8
.i8
    SLOT2XK
    rep #$20
.a16
    lda OBJ_Y,x
    ora OBJ_Y
    and #$FF00                  ; the two high bytes ORed
    sep #$20
.a8
    bne DistanceYToPlayer_at0
    lda OBJ_Y,x                 ; the low bytes' unsigned difference stays a byte subtract (C, V, N, Z are its)
    sec
    sbc OBJ_Y
    bcs DistanceYToPlayer_at1
    eor #$FF
    inc a
DistanceYToPlayer_at1:
    XKEEP
    rts
DistanceYToPlayer_at0:
    lda #$FF
    XKEEP
    rts

; @original SideOfPlayer 6A:62FB
; WHAT IT DOES: Says which side of the player an object is on: bit 0 set when it is left of the player, bit 1 when
; above.
; HOW: On each axis the object's word is read once (X doubled, put back by XKEEP with the flags kept); XBA takes its high byte, nonzero
; decides by its sign (negative is before the player); zero compares the low byte (XBA again) with the player's. The player's high byte is not looked at. The bit for X goes to zTemp00,
; which is read back at the end.
; Entry: X object. Exit: A the bits, N and Z from it, C from the last compare made (Y's when the Y high byte is
; zero, else X's when that is zero), else kept. zTemp00 bit 0. X, Y and V kept.
SideOfPlayer:
.a8
.i8
    SLOT2XK
    rep #$20
.a16
    lda OBJ_X,x
    sep #$20
.a8
    xba                         ; A the high byte, N and Z from it; B the low byte
    bne SideOfPlayer_at0
    xba                         ; A the low byte
    cmp OBJ_X
    bcs SideOfPlayer_at1
    bra SideOfPlayer_at2
SideOfPlayer_at0:
    bpl SideOfPlayer_at1
SideOfPlayer_at2:
    lda #$01
    sta <zTemp00
    bra SideOfPlayer_at3
SideOfPlayer_at1:
    stz <zTemp00
SideOfPlayer_at3:
    rep #$20
.a16
    lda OBJ_Y,x
    sep #$20
.a8
    xba                         ; A the high byte, N and Z from it; B the low byte
    bne SideOfPlayer_at4
    xba                         ; A the low byte
    cmp OBJ_Y
    bcs SideOfPlayer_at5
    bra SideOfPlayer_at6
SideOfPlayer_at4:
    bpl SideOfPlayer_at5
SideOfPlayer_at6:
    lda <zTemp00
    ora #$02
    XKEEP
    rts
SideOfPlayer_at5:
    lda <zTemp00
    XKEEP
    rts

; @original MoveAndLand 6A:632D
; WHAT IT DOES: One frame of a falling, walking object: moves it, applies gravity, lands it on floor (stopping its
; fall) and pushes it out of walls.
; HOW: ApplyVelocity, ApplyGravity; a floor probe only when not rising, then a wall probe.
; Entry: A probe height, X object, Y column, C in (kept to the lookups). Exit: A bit 0 landed, bit 1 walled; C 1
; if walled; N and Z from A. Y and V as the probes left them. X kept.
MoveAndLand:
.a8
.i8
    sta <zProduct1
    CALL VecApplyVelocity
    stz WorkByteA
    stz WorkByteB
    jsr ApplyGravity
    LDA_HI OBJ_VY
    bmi MoveAndLand_at0
    lda #$09
    jsr ProbeTerrain
    and #$01
    beq MoveAndLand_at0
    inc WorkByteB
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    stz OBJ_VY,x
    sep #$20
.a8
    plx
MoveAndLand_at0:
    lda #$22
    jsr ProbeTerrain
    and #$02
    beq MoveAndLand_at1
    lda WorkByteB
    ora #$02
    sec
    rts
MoveAndLand_at1:
    lda WorkByteB
    clc
    rts

; @original StopOnLanding 6A:6367
; WHAT IT DOES: One frame of a thrown object that stops dead where it lands: moves it, applies gravity, and on
; landing zeroes all its speed.
; HOW: The start of MoveAndLand, then runs into StopOnLandingNoMove.
; Entry: A probe height, X object, Y column, C in. Exit: as StopOnLandingNoMove.
StopOnLanding:
.a8
.i8
    sta <zProduct1
    CALL VecApplyVelocity
    stz WorkByteA
    stz WorkByteB
    jsr ApplyGravity

; @original StopOnLandingNoMove 6A:6375
; WHAT IT DOES: The landing half of StopOnLanding, for a caller that has moved the object itself.
; HOW: Floor probe with the overlay's second lookup when not rising, then the wall probe and the stop.
; Entry: X object, Y column, zProduct1 probe height, WorkByteA clear, C in. Exit: A bit 0 landed, bit 1 walled; C 1
; if landed; N and Z from A. Y and V as the probes left them.
StopOnLandingNoMove:
.a8
.i8
    LDA_HI OBJ_VY
    bmi StopOnLandingNoMove_at0
    lda #$09
    jsr ProbeTerrainAlt
    sta WorkByteA
StopOnLandingNoMove_at0:
    lda #$22
    jsr ProbeTerrain
    and #$02
    sta WorkByteB
    lda WorkByteA
    and #$01
    beq StopOnLandingNoMove_at1
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    stz OBJ_VX,x
    stz OBJ_VY,x
    sep #$20
.a8
    plx
    lda WorkByteB
    ora #$01
    sec
    rts
StopOnLandingNoMove_at1:
    lda WorkByteB
    clc
    rts

; @original StopOnLandingFrontColumn 6A:63AB
; WHAT IT DOES: StopOnLanding, reading only the first column of floor.
; HOW: The same start, ProbeTerrainFrontColumn for the floor, the same end.
; Entry: A probe height, X object, Y column, C in. Exit: as StopOnLandingNoMove.
StopOnLandingFrontColumn:
.a8
.i8
    sta <zProduct1
    CALL VecApplyVelocity
    stz WorkByteA
    stz WorkByteB
    jsr ApplyGravity
    LDA_HI OBJ_VY
    bmi StopOnLandingNoMove_at0
    lda #$09
    jsr ProbeTerrainFrontColumn
    sta WorkByteA
    bra StopOnLandingNoMove_at0

; @original ApplyGravity 6A:63ED
; WHAT IT DOES: Pulls an object down: adds $38/256 pixel a frame to its Y speed, until the speed reaches 7 pixels a
; frame.
; HOW: Rising speeds always gain; falling speeds of 7 or more do not. The gaining case jumps to
; ApplyGravityUnlimited (above), which the original runs on into.
; Entry: X object. Exit, at the limit: A the speed high, N and Z of A - 7, C 1. Exit, gaining: as
; ApplyGravityUnlimited. X and Y kept.
ApplyGravity:
.a8
.i8
    LDA_HI OBJ_VY
    bmi ApplyGravity_gain
    cmp #$07
    bcs ApplyGravity_done
ApplyGravity_gain:
    jmp ApplyGravityUnlimited
ApplyGravity_done:
    rts
