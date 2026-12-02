; Richter's terrain probes: asm/rondo/object/player_terrain.s converted for the SA-1 (the routines Stage 0
; runs, and the two its branches reach). Conventions: snes/game/player_input.s's head.
;
; The original's HuC6280 instructions with no 65816 form are written to leave exactly what the original's
; Exit says (and the trace shows): BBR/BBS test a bit with A and the flags kept (PHP and PHA around the
; test); RMB clears a bit with TRB where A and Z are free; CLA keeps the flags (PHP, LDA #0, PLP); TST is
; BIT with the mask in A where N, V and Z are its result.

.p816
.include "state.inc"

.export RichterSolidUnderColumn, RichterReadUnderFeet, RichterReadBelow, RichterReadIfOnPage
.export RichterColumnOffset, RichterUpHeld, RichterJumpPressed, RichterHasNoFooting, RichterLedgeCheck
.export RichterLedgeLow, RichterLedgeHigh, RichterLandOnFloor, RichterLiftByColumn, RichterColumnsBlocked
.export RichterFloorCheck, RichterFloorOddScreen, RichterLowColumnsBlocked, RichterReadColumns, RichterWall
.export RichterWallPushed, RichterFloor
.import TerrainTileRead
.import RichterColumnOffsets, RichterWallReach, RichterWallLift, RichterWallLiftHigh, RichterWallPushBits

.segment "CODE"
.a8
.i8

; @original RichterSolidUnderColumn 6D:AA2F
; WHAT IT DOES: Whether the column has solid ground just under his feet: the terrain 14 pixels below his
; Y at the column, slopes and steps not counted.
; HOW: RichterColumnOffset and RichterReadBelow; bits 0 and 7 of the answer, 0 for a slope ($81).
; Entry: X column. Exit: A the answer, N and Z from it. X kept; Y, C and V from the read.
RichterSolidUnderColumn:
    jsr RichterColumnOffset
    clc
    adc OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$0E
    jsr RichterReadBelow
    and #$81
    bpl @done
    lda #$00
@done:
    rts

; @original RichterReadUnderFeet 6D:AA48
; WHAT IT DOES: The terrain under his feet: 30 pixels below his Y, at his X.
; HOW: RichterReadBelow.
; Entry: nothing. Exit: as the read.
RichterReadUnderFeet:
    lda OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$1E
    jmp RichterReadBelow

; @original RichterReadBelow 6D:B6DD
; WHAT IT DOES: The terrain at a point below him on the top screen: none (0) when the row's add carried
; past the screen's foot.
; HOW: zTemp00-03 made the point (X high byte 0, Y high byte 0) and TerrainTileRead (the stage's vector).
; Entry: A row, C its add's carry, zTemp00 X. Exit: as the read, or A 0 with N, Z, C and V kept.
RichterReadBelow:
    sta <zTemp02
    bcs ReadBelowNone
    stz <zTemp03
ReadBelowRead:
    stz <zTemp01
    jmp TerrainTileRead
ReadBelowNone:
    php                         ; the original's CLA: A 0, the flags kept
    lda #$00
    plp
    rts

; @original RichterReadIfOnPage 6D:B6F4
; WHAT IT DOES: The terrain at a point, unless the caller's test says it is off the page.
; HOW: Z set reads; otherwise none, as RichterReadBelow's.
; Entry: Z from that byte, zTemp00-03 the point. Exit: as the read, or A 0 with N and Z kept.
RichterReadIfOnPage:
    bne ReadBelowNone
    jmp TerrainTileRead

; @original RichterColumnOffset 6D:B6F9
; WHAT IT DOES: How far across a probe column lies from his X, by column and facing.
; HOW: RichterColumnOffsets by twice the column plus the facing.
; Entry: X column. Exit: A the offset, N and Z from it, Y its index, C and V from the index's add. X kept.
RichterColumnOffset:
    txa
    asl a
    clc
    adc OBJ_FACING_LEFT
    tay
    lda RichterColumnOffsets,y
    rts

; @original RichterUpHeld 6D:B868
; WHAT IT DOES: Whether up is held.
; HOW: Bit 6 of zPadHeld into C (the original's BBS6: A and the other flags kept).
; Entry: nothing. Exit: C the answer. All else kept.
RichterUpHeld:
    php
    pha
    lda <zPadHeld
    and #$40
    bne @held
    pla
    plp
    clc
    rts
@held:
    pla
    plp
    sec
    rts

; @original RichterJumpPressed 6D:B87E
; WHAT IT DOES: Whether the jump button was newly pressed.
; HOW: Bit 0 of zPadPressed into C (the original's BBS0: A and the other flags kept).
; Entry: nothing. Exit: C the answer. All else kept.
RichterJumpPressed:
    php
    pha
    lda <zPadPressed
    and #$01
    bne @pressed
    pla
    plp
    clc
    rts
@pressed:
    pla
    plp
    sec
    rts

; @original RichterHasNoFooting 6D:B885
; WHAT IT DOES: Whether he stands on nothing: no floor in the columns read, or no solid ground under the
; column that has one.
; HOW: RichterFloorCheck, then RichterSolidUnderColumn.
; Entry: nothing. Exit: C the answer; A, X, Y and V as the last step left them.
RichterHasNoFooting:
    jsr RichterFloorCheck
    bcc @none
    jsr RichterSolidUnderColumn
    beq @solid
@none:
    sec
    rts
@solid:
    clc
    rts

; @original RichterLedgeCheck 6D:BA41
; WHAT IT DOES: Whether he is at a ledge he may climb or drop by: the low probes, then the high ones;
; never while a push has bit 0.
; HOW: Bit 0 of zPlayerPush (the original's TST: A kept, N, V and Z from it), RichterLedgeLow,
; RichterLedgeHigh.
; Entry: nothing. Exit: C the answer, with what the last step left.
RichterLedgeCheck:
    xba
    lda #$01
    bit <zPlayerPush
    php
    xba
    plp
    bne LedgeNone
    jsr RichterLedgeLow
    bcs LedgeFound
    jsr RichterLedgeHigh
    bcs LedgeFound
LedgeNone:
    clc
    rts

; @original RichterLedgeLow 6D:BA50
; WHAT IT DOES: A ledge at the low probes: a column blocked low, at the middle column or with bit 5 of its
; terrain clear only while down is held.
; HOW: RichterLowColumnsBlocked; bit 4 of zPadHeld (the original's BBR4: A and the flags kept).
; Entry: nothing. Exit: C set at a ledge, A the bit looked at, X the column; else C clear (A 0, X 2 when no
; column blocks).
RichterLedgeLow:
    jsr RichterLowColumnsBlocked
    beq LedgeNone
    and #$20
    beq @need_down
    cpx #$02
    bne @found
@need_down:
    php
    pha
    lda <zPadHeld
    and #$10
    bne @down
    pla
    plp
    bra LedgeNone
@down:
    pla
    plp
@found:
    stz <zTemp01
    sec
    rts

; @original RichterLedgeHigh 6D:BA64
; WHAT IT DOES: A ledge at the high probes: a column blocked high, at the middle column or with bit 5 of
; its terrain clear only while up is held.
; HOW: RichterColumnsBlocked; bit 6 of zPadHeld (the original's BBR6: A and the flags kept).
; Entry: nothing. Exit: C set at a ledge with A 1, X the column; else C clear (A the bit looked at, X 2 when
; no column blocks).
RichterLedgeHigh:
    jsr RichterColumnsBlocked
    beq LedgeNone
    and #$20
    beq @need_up
    cpx #$02
    bne @found
@need_up:
    php
    pha
    lda <zPadHeld
    and #$40
    bne @up
    pla
    plp
    bra LedgeNone
@up:
    pla
    plp
@found:
    lda #$01
    sta <zTemp01
LedgeFound:
    sec
    rts

; @original RichterLandOnFloor 6D:BA7A
; WHAT IT DOES: With a floor in the columns read, lifts him onto it.
; HOW: RichterFloorCheck, then RichterLiftByColumn.
; Entry: nothing. Exit: as RichterLiftByColumn, or as RichterFloorCheck with no floor.
RichterLandOnFloor:
    jsr RichterFloorCheck
    bcs RichterLiftByColumn
    rts

; @original RichterLiftByColumn 6D:BA80
; WHAT IT DOES: Lifts him by how far the column's probe went into its tile, and clears that; at the top
; of the map he stays at Y 2.
; HOW: OBJ_Y (one word) less the column's row, sign-extended through zTemp10, a byte at a time as the
; original (its carry and overflow are the exit's); below 0, Y is 2.
; Entry: X column. Exit: A his Y high byte, or 2 at the top; N and Z from it; C and V from the subtract.
; X and Y kept. Clobbers zTemp10.
RichterLiftByColumn:
    stz <zTemp10
    lda RichterColumnRow,x
    bpl @positive
    dec <zTemp10
@positive:
    lda OBJ_Y
    sec
    sbc RichterColumnRow,x
    sta OBJ_Y
    lda OBJ_Y+1
    sbc <zTemp10
    sta OBJ_Y+1
    bmi @top
    stz RichterColumnRow,x
    rts
@top:
    lda #$02
    sta OBJ_Y
    stz OBJ_Y+1
    stz RichterColumnRow,x
    rts

; @original RichterColumnsBlocked 6D:BAAD
; WHAT IT DOES: The first of the two high columns whose terrain has bit 2 or 5.
; HOW: RichterColumnHit, columns 0 and 1.
; Entry: nothing. Exit: at one, A those bits, X the column; else A 0, X 2, C 1, Z 1. V and, at one, C
; kept. Y kept.
RichterColumnsBlocked:
    ldx #$00
@next:
    lda RichterColumnHit,x
    and #$24
    beq @clear
    rts
@clear:
    inx
    cpx #$02
    bne @next
    rts

; @original RichterFloorCheck 6D:BAC2
; WHAT IT DOES: Whether the columns read found a floor: the first column with bit 0 or 7 (a slope counts
; only at column 0); on an odd screen, column 0 at once. A push with bit 0 set gives the push's own row.
; Clears bits 0 and 5 of zPlayerPush as the original says.
; HOW: RichterColumnHit, zPlayerPush, zFieldCA and zPushYHi. The original's RMB is TRB; its TST #$01 is
; BIT with 1 in A, A being 0 there.
; Entry: nothing. Exit: C the answer, X the column. A, N, Z and V as the path left them.
RichterFloorCheck:
    lda OBJ_X+1
    and #$01
    bne RichterFloorOddScreen
    ldx #$00
FloorNext:
    lda RichterColumnHit,x
    and #$81
    bne FloorFound
FloorSkip:
    inx
    cpx #$03
    bne FloorNext
    lda #$01                    ; TST #$01 with A 0: N, V and Z from zPlayerPush
    bit <zPlayerPush
    bne FloorPushed
    lda #$21                    ; RMB0, RMB5
    trb <zPlayerPush
    lda #$00                    ; A 0 and the TST's flags again (bits 7 and 6 are untouched)
    bit <zPlayerPush
    clc
    rts
FloorFound:
    bpl FloorAt
    cpx #$00
    bne FloorSkip
FloorAt:
    lda #$01                    ; RMB0
    trb <zPlayerPush
    lda <zFieldCA
    bpl FloorPushRow
FloorLiftOk:
    pha                         ; RMB5, A and N, Z kept
    lda #$20
    trb <zPlayerPush
    pla
    sec
    rts
FloorPushRow:
    lda <zPushYHi
    bpl FloorLiftOk
    sec
    rts
FloorPushed:
    ldx #$00
    lda <zFieldCA
    sta RichterColumnRow,x
    sec
    rts

; @original RichterFloorOddScreen 6D:BABC
; WHAT IT DOES: On an odd screen, a floor at column 0 with no depth.
; HOW: RichterColumnRow's column 0 cleared, then RichterFloorCheck's floor found.
; Entry: nothing. Exit: as RichterFloorCheck finding a floor at column 0.
RichterFloorOddScreen:
    ldx #$00
    stz RichterColumnRow,x
    bra FloorFound

; @original RichterLowColumnsBlocked 6D:BAFF
; WHAT IT DOES: The first of the two columns, read 18 pixels below his Y, whose terrain has bit 2 or 5.
; HOW: RichterColumnOffset and RichterReadBelow for columns 0 and 1.
; Entry: nothing. Exit: at one, A those bits, X the column; else A 0, X 2, C 1, Z 1. Y and V from the
; last read.
RichterLowColumnsBlocked:
    ldx #$00
@next:
    jsr RichterColumnOffset
    clc
    adc OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$12
    jsr RichterReadBelow
    and #$24
    beq @clear
    rts
@clear:
    inx
    cpx #$02
    bne @next
    rts

; @original RichterReadColumns 6D:BB23
; WHAT IT DOES: Reads the terrain at his five probe columns, 22 pixels below his Y: what each found, how
; far into its tile, and the pixel across it.
; HOW: RichterColumnOffset and RichterReadBelow per column into RichterColumnHit, RichterColumnRow and
; RichterColumnX.
; Entry: nothing. Exit: A the last column's X, X 5, N 0, Z 1, C 1, Y and V from the last read, or its
; row's add if that passed the screen. Clobbers zTemp00-03, zTemp10.
RichterReadColumns:
    lda #$16
    sta <zTemp10
    ldx #$00
@next:
    jsr RichterColumnOffset
    clc
    adc OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc <zTemp10
    jsr RichterReadBelow
    sta RichterColumnHit,x
    lda <zTemp02
    sta RichterColumnRow,x
    lda <zTemp00
    sta RichterColumnX,x
    inx
    cpx #$05
    bne @next
    rts

; @original RichterWall 6D:BB6E
; WHAT IT DOES: Whether a wall stands at his side: the terrain at up to six heights beside him (fewer in
; the air states), bit 1; a push with the side's bit counts as a wall at once; never while he may leave the
; map's top.
; HOW: RichterWallReach, RichterWallLift and RichterWallLiftHigh by side and height; OBJ_X and OBJ_Y a byte
; at a time into the point; RichterReadIfOnPage with Z from the point's Y high byte.
; Entry: Y side. Exit: A 2 with N 0, Z 0 at a wall, zTemp00 how deep; else Z set. Other registers and flags
; as the last step left them.
RichterWall:
    lda PlayerMayLeaveTop
    cmp #$01
    beq @done
    lda <zPlayerPush
    and RichterWallPushBits,y
    bne RichterWallPushed
    lda RichterWallReach,y
    sta <zTemp10
    lda OBJ_STATE
    cmp #$03
    beq @air
    cmp #$04
    beq @air
    cmp #$02
    beq @crouch
    ldx #$00
@probe:
    lda OBJ_X
    clc
    adc <zTemp10
    sta <zTemp00
    stz <zTemp01
    lda OBJ_Y
    clc
    adc RichterWallLift,x
    sta <zTemp02
    lda OBJ_Y+1
    adc RichterWallLiftHigh,x
    sta <zTemp03
    jsr RichterReadIfOnPage
    and #$02
    bne @done
    inx
    cpx #$06
    bne @probe
@done:
    rts
@air:
    ldx #$05
    bra @probe
@crouch:
    ldx #$03
    bra @probe

; @original RichterWallPushed 6D:BB67
; WHAT IT DOES: A push counts as a wall: how deep is the push's.
; HOW: zPlayerPushDepth into zTemp00.
; Entry: nothing. Exit: A 2, N and Z clear. X, Y, C and V kept.
RichterWallPushed:
    lda <zPlayerPushDepth
    sta <zTemp00
    lda #$02
    rts

; @original RichterFloor 6D:BBC1
; WHAT IT DOES: Puts him on the floor the columns find: reads them, and with a floor not a slope under the
; column, lifts him by the column's depth; at the map's top he stays at Y 2. Not while he may leave the top;
; a push with bit 5 says no floor.
; HOW: RichterReadColumns, RichterFloorCheck, then the terrain 14 below at the column; OBJ_Y less the row a
; byte at a time.
; Entry: X kept unless a column was found. Exit: A 1 and N 0, Z 0 on a floor, else A 0, Z set. C from the
; lift, V as the last step left it. Clobbers zTemp00-03, zTemp10.
RichterFloor:
    lda PlayerMayLeaveTop
    bne @none
    jsr RichterReadColumns
    jsr RichterFloorCheck
    bcc @none
    jsr RichterColumnOffset
    clc
    adc OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$0E
    jsr RichterReadBelow
    and #$81
    beq @lift
    bmi @lift
    bra @none
@lift:
    stz <zTemp10
    lda RichterColumnRow,x
    bpl @positive
    dec <zTemp10
@positive:
    lda OBJ_Y
    sec
    sbc RichterColumnRow,x
    sta OBJ_Y
    lda OBJ_Y+1
    sbc <zTemp10
    sta OBJ_Y+1
    bmi @top
    lda #$20                    ; the original's TST #$20: A is loaded next, N, V and Z its own
    bit <zPlayerPush
    bne @none
    lda #$01
    rts
@none:
    lda #$00
    rts
@top:
    lda #$02
    sta OBJ_Y
    stz OBJ_Y+1
    lda #$01
    rts
