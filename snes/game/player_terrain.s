; Richter's terrain probes: asm/rondo/object/player_terrain.s converted for the SA-1 (the routines Stage 0
; runs, and the two its branches reach). Conventions: snes/game/player_input.s's head.
;
; The original's HuC6280 instructions with no 65816 form are written to leave exactly what the original's
; Exit says (and the trace shows): BBR/BBS test a bit with A and the flags kept (PHP and PHA around the
; test); RMB clears a bit with TRB where A and Z are free; CLA keeps the flags (PHP, LDA #0, PLP); TST is
; BIT with the mask in A where N, V and Z are its result.

.p816
.include "state.inc"
.include "huc.inc"

.export RichterSolidUnderColumn, RichterReadUnderFeet, RichterReadBelow, RichterReadIfOnPage
.export RichterColumnOffset, RichterUpHeld, RichterJumpPressed, RichterHasNoFooting, RichterLedgeCheck
.export RichterLedgeLow, RichterLedgeHigh, RichterLandOnFloor, RichterLiftByColumn, RichterColumnsBlocked
.export RichterFloorCheck, RichterFloorOddScreen, RichterLowColumnsBlocked, RichterReadColumns, RichterWall
.export RichterWallPushed, RichterFloor
.export RichterReadAbove, RichterReadOnScreen, RichterJumpOrClimb, RichterLadderCheck, RichterLadderPoint, RichterReadColumnsHigh
.export MariaReadBelow, MariaColumnOffset, MariaLiftByColumn, MariaReadColumnsHigh, MariaReadColumns, MariaReadIfOnPage
.export MariaFloorOddScreen, MariaFloorCheck, MariaWallPushed, MariaWall, MariaFloor, MariaJumpPressed
.export MariaSolidUnderColumn, MariaReadUnderFeet, MariaReadAbove, MariaReadOnScreen, MariaMarkedAbove
.export MariaFeetMarked, MariaUpOrMarkedAbove, MariaUpHeld, MariaHasNoFooting, MariaLedgeCheck, MariaLedgeLow
.export MariaLedgeHigh, MariaLandOnFloor, MariaColumnsBlocked, MariaLowColumnsBlocked, MariaLadderCheck, MariaLadderPoint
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
    .a8
    .i8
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
    .a8
    .i8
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
    .a8
    .i8
    sta <zTemp02
    bcs ReadBelowNone
    stz <zTemp03
ReadBelowRead:
    stz <zTemp01
    JUMP TerrainTileRead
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
    .a8
    .i8
    bne ReadBelowNone
    JUMP TerrainTileRead

; @original RichterColumnOffset 6D:B6F9
; WHAT IT DOES: How far across a probe column lies from his X, by column and facing.
; HOW: RichterColumnOffsets by twice the column plus the facing.
; Entry: X column. Exit: A the offset, N and Z from it, Y its index, C and V from the index's add. X kept.
RichterColumnOffset:
    .a8
    .i8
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
    .a8
    .i8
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
    .a8
    .i8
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
    .a8
    .i8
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
    .a8
    .i8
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
    .a8
    .i8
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
    .a8
    .i8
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
    .a8
    .i8
    jsr RichterFloorCheck
    bcs RichterLiftByColumn
    rts

; @original RichterLiftByColumn 6D:BA80
; WHAT IT DOES: Lifts him by how far the column's probe went into its tile, and clears that; at the top
; of the map he stays at Y 2.
; HOW: OBJ_Y (one word) less the column's row, sign extended to 16 bits (through zTemp10, which the original clobbers too), one 16-bit subtract; the Y high byte is reloaded (XBA) for the exit's A, N and Z; C and V are the subtract's. Below 0, Y is 2 (one word store).
; Entry: X column. Exit: A his Y high byte, or 2 at the top; N and Z from it; C and V from the subtract.
; X and Y kept. Clobbers zTemp10.
RichterLiftByColumn:
    .a8
    .i8
    lda RichterColumnRow,x
    rep #$20
    .a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080                  ; the depth, sign extended to 16 bits
    sta <zTemp10
    lda OBJ_Y
    sec
    sbc <zTemp10
    sta OBJ_Y                   ; his Y less the depth: one word subtract (C, V, N identical)
    sep #$20
    .a8
    xba                         ; A the Y high byte, N and Z from it, as the original
    bmi @top
    stz RichterColumnRow,x
    rts
@top:
    rep #$20
    .a16
    lda #$0002
    sta OBJ_Y
    sep #$20
    .a8
    lda #$02                    ; (the original's A and flags: A 2)
    stz RichterColumnRow,x
    rts

; @original RichterColumnsBlocked 6D:BAAD
; WHAT IT DOES: The first of the two high columns whose terrain has bit 2 or 5.
; HOW: RichterColumnHit, columns 0 and 1.
; Entry: nothing. Exit: at one, A those bits, X the column; else A 0, X 2, C 1, Z 1. V and, at one, C
; kept. Y kept.
RichterColumnsBlocked:
    .a8
    .i8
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
    .a8
    .i8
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
    .a8
    .i8
    ldx #$00
    stz RichterColumnRow,x
    bra FloorFound

; @original RichterLowColumnsBlocked 6D:BAFF
; WHAT IT DOES: The first of the two columns, read 18 pixels below his Y, whose terrain has bit 2 or 5.
; HOW: RichterColumnOffset and RichterReadBelow for columns 0 and 1.
; Entry: nothing. Exit: at one, A those bits, X the column; else A 0, X 2, C 1, Z 1. Y and V from the
; last read.
RichterLowColumnsBlocked:
    .a8
    .i8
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
    .a8
    .i8
    lda #$16
    sta <zTemp10
RichterReadColumns_at0:         ; where RichterReadColumnsHigh joins (the original's label)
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
    .a8
    .i8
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
    .a8
    .i8
    lda <zPlayerPushDepth
    sta <zTemp00
    lda #$02
    rts

; @original RichterFloor 6D:BBC1
; WHAT IT DOES: Puts him on the floor the columns find: reads them, and with a floor not a slope under the
; column, lifts him by the column's depth; at the map's top he stays at Y 2. Not while he may leave the top;
; a push with bit 5 says no floor.
; HOW: RichterReadColumns, RichterFloorCheck, then the terrain 14 below at the column; OBJ_Y less the row as one 16-bit subtract (the row sign extended to 16 bits through zTemp10; the Y high byte reloaded by XBA for the sign test; C and V are the subtract's); the top is one word store.
; Entry: X kept unless a column was found. Exit: A 1 and N 0, Z 0 on a floor, else A 0, Z set. C from the
; lift, V as the last step left it. Clobbers zTemp00-03, zTemp10.
RichterFloor:
    .a8
    .i8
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
    lda RichterColumnRow,x
    rep #$20
    .a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080                  ; the depth, sign extended to 16 bits
    sta <zTemp10
    lda OBJ_Y
    sec
    sbc <zTemp10
    sta OBJ_Y                   ; his Y less the depth: one word subtract (C, V, N identical)
    sep #$20
    .a8
    xba                         ; A the Y high byte, N and Z from it, as the original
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
    rep #$20
    .a16
    lda #$0002
    sta OBJ_Y
    sep #$20
    .a8
    lda #$01
    rts

; ---- the routines the first conversion did not reach: Richter's ladder check and its helpers, and Maria's copies ----

; @original RichterReadAbove 6D:B6D2
; WHAT IT DOES: Reads the terrain at a row that may lie above the map: a row off the top reads as nothing.
; HOW: The row's add, with its carry, decides the point's Y high byte; only zero is read (RichterReadBelow's read
; and none). The original's CLA keeps C, which the ADC then adds.
; Entry: A row, C its add's carry: set while the row stays on the map. zTemp00 X. Exit: as the read, or A 0 with
; N and Z from the add.
RichterReadAbove:
    .a8
    .i8
    sta <zTemp02
    lda #$00
    adc #$FF
    sta <zTemp03
    beq @read
    jmp ReadBelowNone
@read:
    jmp ReadBelowRead

; @original RichterReadOnScreen 6D:B6EA
; WHAT IT DOES: Reads the terrain at a row, the Y high byte taken from Richter's own.
; HOW: His Y high byte plus the carry from the row's add.
; Entry: A row, C its add's carry, zTemp00 X. Exit: as the read.
RichterReadOnScreen:
    .a8
    .i8
    sta <zTemp02
    lda #$00
    adc OBJ_Y+1
    sta <zTemp03
    jmp ReadBelowRead

; @original RichterJumpOrClimb 6D:B86F
; WHAT IT DOES: Says whether jump was pressed and he may act on it: with up held, only if there is a ladder to take.
; HOW: RichterJumpPressed, then RichterLadderCheck when up is held; the latched buttons clear. The original's TST of
; zPadHeld keeps A and C (TST_KEEP).
; Entry: nothing. Exit: C the answer, with what the last step left.
RichterJumpOrClimb:
    .a8
    .i8
    jsr RichterJumpPressed
    bcc @no
    stz PadForcedPressB
    TST_KEEP $40, <zPadHeld
    beq @yes
    jmp RichterLadderCheck
@no:
    clc
    rts
@yes:
    sec
    rts

; @original RichterLadderCheck 6D:B893
; WHAT IT DOES: Says whether there is something to climb down from here: looks downward from $18 below him, a tile
; at a time, for the first solid tile with one of bits 0 or 2 above it.
; HOW: The section's camera mode settles it in two cases; low on the screen it cannot be (one word compare of OBJ_Y with $00B0: C identical, A is dead). The terrain read is TerrainTileRead (the original's vector to it). 16-bit: the offset word zTemp10-11 is set to $0018 and moved by one word add of $FFF8; its low byte alone steps by 8 (the carry out is tested).
; Entry: nothing. Exit: C the answer. A, Y and V as the last step left them. X kept. Clobbers zTemp00-03, zTemp10-11.
RichterLadderCheck:
    .a8
    .i8
    lda CameraMode
    cmp #$01
    beq @no
    lda CameraMode
    cmp #$18
    beq @yes
    rep #$20
    .a16
    lda OBJ_Y
    cmp #$00B0                  ; the original: high byte not 0, or low byte $B0 or more
    sep #$20
    .a8
    bcs @no
    rep #$20
    .a16
    lda #$0018
    sta <zTemp10                ; the offset word
    sep #$20
    .a8
    jsr RichterLadderPoint
    bne @no
    CALL TerrainTileRead
    and #$01
    bne @no
    bra @step
@look:
    jsr RichterLadderPoint
    bne @no
    CALL TerrainTileRead
    and #$01
    bne @found
@step:
    lda #$08
    clc
    adc <zTemp10
    sta <zTemp10
    bcs @no
    bra @look
@found:
    rep #$20
    .a16
    lda <zTemp10
    clc
    adc #$FFF8                  ; the offset less 8, one word add
    sta <zTemp10
    sep #$20
    .a8
    jsr RichterLadderPoint
    CALL TerrainTileRead
    and #$05
    beq @yes
    bra @no
@yes:
    sec
    rts
@no:
    clc
    rts

; @original RichterLadderPoint 6D:B8F2
; WHAT IT DOES: Sets the point the ladder check reads: his X, and his Y plus the offset in zTemp10-11, into zTemp00-03.
; HOW: Two 16-bit runs: the point's X (his low byte, high byte 0) and Y (his Y plus the offset in zTemp10-11, one word add: C and V are the original's; the Y high byte is reloaded by XBA for the exit's A, N and Z).
; Entry: zTemp10-11 the offset. Exit: A the Y high byte of the point, N, Z, C and V from its add. X and Y kept.
RichterLadderPoint:
    .a8
    .i8
    rep #$20
    .a16
    lda OBJ_X
    and #$00FF
    sta <zTemp00                ; the point's X: his low byte, high byte 0
    lda OBJ_Y
    clc
    adc <zTemp10
    sta <zTemp02                ; the point's Y: his Y plus the offset, one word add
    sep #$20
    .a8
    xba                         ; A the point's Y high byte, N and Z from it (C and V are the add's)
    rts

; @original RichterReadColumnsHigh 6D:BB1D
; WHAT IT DOES: Reads the five columns of terrain at his waist.
; HOW: As RichterReadColumns, $0B below his position (it joins that routine after its first two instructions).
; Entry and exit: as RichterReadColumns.
RichterReadColumnsHigh:
    .a8
    .i8
    lda #$0B
    sta <zTemp10
    jmp RichterReadColumns_at0

; ---- Maria: her player overlay's copies of the probes (the same instructions at her addresses; her tables) ----
; @disc load stage 0 1
; @disc bytes MariaColumnOffsets 6D:BE69 10
; @disc bytes MariaWallReach 6D:BE73 2
; @disc bytes MariaWallLift 6D:BE75 6
; @disc bytes MariaWallLiftHigh 6D:BE7B 6
; @disc bytes MariaWallPushBits 6D:BE81 2

; @original MariaReadBelow 6D:BA0E
; WHAT IT DOES: RichterReadBelow in Maria's overlay (01DD): reads the terrain at a row on the first screen down; a row
; past it reads as nothing.
; HOW: The same instructions as RichterReadBelow; the original's jump to the stage's terrain vector is TerrainTileRead.
; Entry, exit: as RichterReadBelow.
MariaReadBelow:
    .a8
    .i8
    sta <zTemp02
    bcs MariaReadBelowNone
    stz <zTemp03
MariaReadBelowRead:
    stz <zTemp01
    JUMP TerrainTileRead
MariaReadBelowNone:
    php                         ; the original's CLA: A 0, the flags kept
    lda #$00
    plp
    rts

; @original MariaColumnOffset 6D:BA20
; WHAT IT DOES: RichterColumnOffset in Maria's overlay: how far across a probe's column lies, by column and facing.
; HOW: The same instructions, with her overlay's table.
; Entry, exit: as RichterColumnOffset.
MariaColumnOffset:
    .a8
    .i8
    txa
    asl a
    clc
    adc OBJ_FACING_LEFT
    tay
    lda MariaColumnOffsets,y
    rts

; @original MariaLiftByColumn 6D:BDA4
; WHAT IT DOES: Lifts Maria out of the floor by how deep this column read; above the top of the map she is put at 0.
; HOW: Her Y less the column's depth in RichterColumnRow, signed: one 16-bit subtract of the depth sign extended to 16 bits (through zTemp10, which the original clobbers too); the Y high byte is reloaded (XBA) for the exit's A, N and Z. Unlike RichterLiftByColumn the depth is not cleared, and a lift past the top leaves her Y at 0 (one word store), not 2.
; Entry: X column. Exit: A her Y high byte, N and Z from it; C and V from the subtract. X and Y kept. Clobbers zTemp10.
MariaLiftByColumn:
    .a8
    .i8
    lda RichterColumnRow,x
    rep #$20
    .a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080                  ; the depth, sign extended to 16 bits
    sta <zTemp10
    lda OBJ_Y
    sec
    sbc <zTemp10
    sta OBJ_Y                   ; his Y less the depth: one word subtract (C, V, N identical)
    sep #$20
    .a8
    xba                         ; A the Y high byte, N and Z from it, as the original
    bmi @top
    rts
@top:
    rep #$20
    .a16
    stz OBJ_Y
    sep #$20
    .a8
    rts

; @original MariaReadColumnsHigh 6D:BE39
; WHAT IT DOES: RichterReadColumnsHigh in Maria's overlay: the five columns of terrain at her waist.
; HOW: As MariaReadColumns, $0B below her position.
; Entry and exit: as RichterReadColumns.
MariaReadColumnsHigh:
    .a8
    .i8
    lda #$0B
    sta <zTemp10
    bra MariaReadColumns_at1

; @original MariaReadColumns 6D:BE3F
; WHAT IT DOES: RichterReadColumns in Maria's overlay: the five columns of terrain under her, into RichterColumnHit,
; RichterColumnRow and RichterColumnX; the step her overlay makes after she has moved.
; HOW: The same instructions as RichterReadColumns, calling MariaColumnOffset and MariaReadBelow.
; Entry, exit: as RichterReadColumns.
MariaReadColumns:
    .a8
    .i8
    lda #$16
    sta <zTemp10
MariaReadColumns_at1:
    ldx #$00
@next:
    jsr MariaColumnOffset
    clc
    adc OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc <zTemp10
    jsr MariaReadBelow
    sta RichterColumnHit,x
    lda <zTemp02
    sta RichterColumnRow,x
    lda <zTemp00
    sta RichterColumnX,x
    inx
    cpx #$05
    bne @next
    rts

; @original MariaReadIfOnPage 6D:BA1B
; WHAT IT DOES: RichterReadIfOnPage in Maria's overlay: reads the terrain at the point in zTemp00-03, unless the Y high
; byte just added is not zero.
; HOW: The same instructions as RichterReadIfOnPage; its branch goes to the end of MariaReadBelow.
; Entry, exit: as RichterReadIfOnPage.
MariaReadIfOnPage:
    .a8
    .i8
    bne MariaReadBelowNone
    JUMP TerrainTileRead

; @original MariaFloorOddScreen 6D:BDD8
; WHAT IT DOES: RichterFloorOddScreen in Maria's overlay: a floor at the first column on an odd screen across.
; HOW: The same instructions. Sits before MariaFloorCheck, which branches back to it.
; Entry, exit: as RichterFloorOddScreen.
MariaFloorOddScreen:
    .a8
    .i8
    ldx #$00
    stz RichterColumnRow,x
    bra MariaFloorFound

; @original MariaFloorCheck 6D:BDDE
; WHAT IT DOES: RichterFloorCheck in Maria's overlay: whether the columns read have a floor under her, and at which.
; HOW: The same instructions as RichterFloorCheck (RMB as TRB, TST as BIT with A 0), branching back to MariaFloorOddScreen
; on an odd screen.
; Entry, exit: as RichterFloorCheck.
MariaFloorCheck:
    .a8
    .i8
    lda OBJ_X+1
    and #$01
    bne MariaFloorOddScreen
    ldx #$00
MariaFloorNext:
    lda RichterColumnHit,x
    and #$81
    bne MariaFloorHit
MariaFloorSkip:
    inx
    cpx #$03
    bne MariaFloorNext
    lda #$01                    ; TST #$01 with A 0: N, V and Z from zPlayerPush
    bit <zPlayerPush
    bne MariaFloorPushed
    lda #$21                    ; RMB0, RMB5
    trb <zPlayerPush
    lda #$00                    ; A 0 and the TST's flags again (bits 7 and 6 are untouched)
    bit <zPlayerPush
    clc
    rts
MariaFloorHit:
    bpl MariaFloorFound
    cpx #$00
    bne MariaFloorSkip
MariaFloorFound:
    lda #$01                    ; RMB0
    trb <zPlayerPush
    lda <zFieldCA
    bpl MariaFloorPushRow
MariaFloorLiftOk:
    pha                         ; RMB5, A and N, Z kept
    lda #$20
    trb <zPlayerPush
    pla
    sec
    rts
MariaFloorPushRow:
    lda <zPushYHi
    bpl MariaFloorLiftOk
    sec
    rts
MariaFloorPushed:
    ldx #$00
    lda <zFieldCA
    sta RichterColumnRow,x
    sec
    rts

; @original MariaWallPushed 6D:BE83
; WHAT IT DOES: RichterWallPushed in Maria's overlay: the wall probe's answer when a push holds her against that side.
; HOW: The same instructions as RichterWallPushed. Sits before MariaWall, which branches back to it.
; Entry, exit: as RichterWallPushed.
MariaWallPushed:
    .a8
    .i8
    lda <zPlayerPushDepth
    sta <zTemp00
    lda #$02
    rts

; @original MariaWall 6D:BE8A
; WHAT IT DOES: RichterWall in Maria's overlay: whether she runs into a wall on one side, and how deep. Her states
; choose the first column otherwise: 3, 4, $0E and $0F start at 5, $0D at 2, the rest at 0.
; HOW: RichterWall's instructions with her overlay's tables, MariaWallPushed and MariaReadIfOnPage, and more
; compares of the state.
; Entry, exit: as RichterWall.
MariaWall:
    .a8
    .i8
    lda PlayerMayLeaveTop
    cmp #$01
    beq @done
    lda <zPlayerPush
    and MariaWallPushBits,y
    bne MariaWallPushed
    lda MariaWallReach,y
    sta <zTemp10
    lda OBJ_STATE
    cmp #$03
    beq @air
    cmp #$04
    beq @air
    cmp #$0D
    beq @low
    cmp #$0F
    beq @air
    cmp #$0E
    beq @air
    ldx #$00
@probe:
    lda OBJ_X
    clc
    adc <zTemp10
    sta <zTemp00
    stz <zTemp01
    lda OBJ_Y
    clc
    adc MariaWallLift,x
    sta <zTemp02
    lda OBJ_Y+1
    adc MariaWallLiftHigh,x
    sta <zTemp03
    jsr MariaReadIfOnPage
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
@low:
    ldx #$02
    bra @probe

; @original MariaFloor 6D:BEE5
; WHAT IT DOES: RichterFloor in Maria's overlay: whether she stands on a floor, and lifts her out of it; a lift past
; the top of the map leaves her Y at 0, not 2.
; HOW: MariaReadColumns, MariaFloorCheck, then the terrain 14 below at the column; OBJ_Y less the row as one 16-bit subtract (the row sign extended to 16 bits through zTemp10; the Y high byte reloaded by XBA for the sign test; C and V are the subtract's); the top is one word store.
; Entry, exit: as RichterFloor.
MariaFloor:
    .a8
    .i8
    lda PlayerMayLeaveTop
    bne @none
    jsr MariaReadColumns
    jsr MariaFloorCheck
    bcc @none
    jsr MariaColumnOffset
    clc
    adc OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$0E
    jsr MariaReadBelow
    and #$81
    beq @lift
    bmi @lift
    bra @none
@lift:
    lda RichterColumnRow,x
    rep #$20
    .a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080                  ; the depth, sign extended to 16 bits
    sta <zTemp10
    lda OBJ_Y
    sec
    sbc <zTemp10
    sta OBJ_Y                   ; his Y less the depth: one word subtract (C, V, N identical)
    sep #$20
    .a8
    xba                         ; A the Y high byte, N and Z from it, as the original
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
    rep #$20
    .a16
    stz OBJ_Y
    sep #$20
    .a8
    lda #$01
    rts

; @original MariaJumpPressed 6D:BB89
; WHAT IT DOES: RichterJumpPressed in Maria's player overlay (01DD), the same instructions at her address.
; HOW: Bit 0 of zPadPressed into C (the original's BBS0: A and the other flags kept).
; Entry, exit: as RichterJumpPressed.
MariaJumpPressed:
    .a8
    .i8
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

; @original MariaSolidUnderColumn 6D:A9C9
; WHAT IT DOES: RichterSolidUnderColumn in Maria's player overlay (01DD).
; HOW: The same instructions, calling MariaColumnOffset and MariaReadBelow.
; Entry, exit: as RichterSolidUnderColumn.
MariaSolidUnderColumn:
    .a8
    .i8
    jsr MariaColumnOffset
    clc
    adc OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$0E
    jsr MariaReadBelow
    and #$81
    bpl @done
    lda #$00
@done:
    rts

; @original MariaReadUnderFeet 6D:A9E2
; WHAT IT DOES: RichterReadUnderFeet in Maria's player overlay (01DD).
; HOW: The same instructions, its tail jump to MariaReadBelow.
; Entry, exit: as RichterReadUnderFeet.
MariaReadUnderFeet:
    .a8
    .i8
    lda OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$1E
    jmp MariaReadBelow

; @original MariaReadAbove 6D:B9F9
; WHAT IT DOES: RichterReadAbove in Maria's player overlay (01DD).
; HOW: The same instructions; its branches go into MariaReadBelow.
; Entry, exit: as RichterReadAbove.
MariaReadAbove:
    .a8
    .i8
    sta <zTemp02
    lda #$00
    adc #$FF
    sta <zTemp03
    beq @read
    jmp MariaReadBelowNone
@read:
    jmp MariaReadBelowRead

; @original MariaReadOnScreen 6D:BA04
; WHAT IT DOES: RichterReadOnScreen in Maria's player overlay (01DD).
; HOW: The same instructions; its branch goes into MariaReadBelow.
; Entry, exit: as RichterReadOnScreen.
MariaReadOnScreen:
    .a8
    .i8
    sta <zTemp02
    lda #$00
    adc OBJ_Y+1
    sta <zTemp03
    jmp MariaReadBelowRead

; @original MariaMarkedAbove 6D:BB25
; WHAT IT DOES: Reads her three columns four rows above her, each a pixel nearer her middle, and says whether one
; has the tile's bit $02.
; HOW: MariaColumnOffset with the offset nudged toward zero, MariaReadAbove.
; Entry: nothing. Exit: at that column, A 2, N and Z from it, X the column; else A 0, X 3, Z and C set. Y, C and V
; as the last read left them. Clobbers zTemp00-03.
MariaMarkedAbove:
    .a8
    .i8
    ldx #$00
@column:
    jsr MariaColumnOffset
    beq @nudged
    bmi @negative
    dec a
    bra @nudged
@negative:
    inc a
@nudged:
    clc
    adc OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$FC
    jsr MariaReadAbove
    and #$02
    beq @next
    rts
@next:
    inx
    cpx #$03
    bne @column
    rts

; @original MariaFeetMarked 6D:BB4B
; WHAT IT DOES: Reads her three columns four rows below her and notes in PlayerFeetOnMark whether one has the tile's
; bit $02.
; HOW: MariaColumnOffset, MariaReadBelow; the byte cleared first and incremented at such a column.
; Entry: nothing. Exit: at that column, A 2, X the column, N and Z from the increment; else A 0, X 3, Z and C set.
; Y, C and V as the last read left them. Clobbers zTemp00-03.
MariaFeetMarked:
    .a8
    .i8
    stz PlayerFeetOnMark
    ldx #$00
@column:
    jsr MariaColumnOffset
    clc
    adc OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$04
    jsr MariaReadBelow
    and #$02
    bne @marked
    inx
    cpx #$03
    bne @column
    rts
@marked:
    inc PlayerFeetOnMark
    rts

; @original MariaUpOrMarkedAbove 6D:BB6F
; WHAT IT DOES: Says whether a column above her has the tile's bit $02, or else whether up is held.
; HOW: MariaMarkedAbove, then on into MariaUpHeld.
; Entry: nothing. Exit: C the answer; A, X, Y, N, Z and V as MariaMarkedAbove left them.
MariaUpOrMarkedAbove:
    .a8
    .i8
    jsr MariaMarkedAbove
    bne MariaUpHeld_at0

; @original MariaUpHeld 6D:BB73
; WHAT IT DOES: RichterUpHeld in Maria's player overlay (01DD), the same bytes.
; HOW: Bit 6 of zPadHeld into C (BBS6_KEEP: A and the other flags kept).
; Entry, exit: as RichterUpHeld.
MariaUpHeld:
    .a8
    .i8
    BBS_KEEP 6, <zPadHeld, MariaUpHeld_at0
    clc
    rts
MariaUpHeld_at0:
    sec
    rts

; @original MariaHasNoFooting 6D:BB90
; WHAT IT DOES: RichterHasNoFooting in Maria's player overlay (01DD).
; HOW: The same instructions with her checks, MariaFloorCheck and MariaSolidUnderColumn.
; Entry, exit: as RichterHasNoFooting.
MariaHasNoFooting:
    .a8
    .i8
    jsr MariaFloorCheck
    bcc @none
    jsr MariaSolidUnderColumn
    beq @solid
@none:
    sec
    rts
@solid:
    clc
    rts

; @original MariaLedgeCheck 6D:BD65
; WHAT IT DOES: RichterLedgeCheck in Maria's player overlay (01DD), on her halves, MariaLedgeLow and MariaLedgeHigh.
; HOW: The same instructions at her addresses.
; Entry: nothing. Exit: C the answer, with what the last half left; held by a push, N and V the push's bits 7 and 6,
; Z and C clear.
MariaLedgeCheck:
    .a8
    .i8
    TST_KEEP $01, <zPlayerPush
    bne MariaLedgeNone
    jsr MariaLedgeLow
    bcs MariaLedgeFound
    jsr MariaLedgeHigh
    bcs MariaLedgeFound
MariaLedgeNone:
    clc
    rts

; @original MariaLedgeLow 6D:BD74
; WHAT IT DOES: RichterLedgeLow in Maria's player overlay (01DD): her three low columns, the third counting only with
; down held.
; HOW: MariaLowColumnsBlocked, the answer's bit $20 and the column against 2, bit 4 of zPadHeld (BBR_KEEP); zTemp01
; cleared at a ledge.
; Entry: nothing. Exit: C set at a ledge; A the bit $20 looked at, X the column, N and Z from the bit or from the
; column less 2. No column: as MariaLowColumnsBlocked with C clear.
MariaLedgeLow:
    .a8
    .i8
    jsr MariaLowColumnsBlocked
    beq MariaLedgeNone
    and #$20
    beq MariaLedgeLowDown
    cpx #$02
    bne MariaLedgeLowFound
MariaLedgeLowDown:
    BBR_KEEP 4, <zPadHeld, MariaLedgeNone
MariaLedgeLowFound:
    stz <zTemp01
    sec
    rts

; @original MariaLedgeHigh 6D:BD88
; WHAT IT DOES: RichterLedgeHigh in Maria's player overlay (01DD): her first three columns, the third counting only
; with up held.
; HOW: MariaColumnsBlocked, the answer's bit $20 and the column against 2, bit 6 of zPadHeld (BBR_KEEP); zTemp01 set
; to 1 at a ledge.
; Entry: nothing. Exit: C set at a ledge with A 1, N and Z from it, X the column; else C clear, A the bit $20
; looked at, N and Z from it or from the column less 2. No column: A 0, X 3, Z set, C clear.
MariaLedgeHigh:
    .a8
    .i8
    jsr MariaColumnsBlocked
    beq MariaLedgeNone
    and #$20
    beq MariaLedgeHighUp
    cpx #$02
    bne MariaLedgeHighFound
MariaLedgeHighUp:
    BBR_KEEP 6, <zPadHeld, MariaLedgeNone
MariaLedgeHighFound:
    lda #$01
    sta <zTemp01
MariaLedgeFound:
    sec
    rts

; @original MariaLandOnFloor 6D:BD9E
; WHAT IT DOES: RichterLandOnFloor in Maria's player overlay (01DD).
; HOW: The same instructions with her checks: MariaFloorCheck, then a branch into MariaLiftByColumn.
; Entry, exit: as RichterLandOnFloor.
MariaLandOnFloor:
    .a8
    .i8
    jsr MariaFloorCheck
    bcc @none
    jmp MariaLiftByColumn
@none:
    rts

; @original MariaColumnsBlocked 6D:BDC9
; WHAT IT DOES: RichterColumnsBlocked in Maria's player overlay (01DD), over three columns, not two.
; HOW: RichterColumnsBlocked's body, with the count her CPX compares with.
; Entry: nothing. Exit: as RichterColumnsBlocked, X 3 when no column blocks.
MariaColumnsBlocked:
    .a8
    .i8
    ldx #$00
@next:
    lda RichterColumnHit,x
    and #$24
    beq @clear
    rts
@clear:
    inx
    cpx #$03
    bne @next
    rts

; @original MariaLowColumnsBlocked 6D:BE1B
; WHAT IT DOES: RichterLowColumnsBlocked in Maria's player overlay (01DD), over three columns, not two.
; HOW: RichterLowColumnsBlocked's body with her column offset and read (MariaColumnOffset, MariaReadBelow) and the
; count her CPX compares with.
; Entry: nothing. Exit: as RichterLowColumnsBlocked, X 3 when no column blocks.
MariaLowColumnsBlocked:
    .a8
    .i8
    ldx #$00
@next:
    jsr MariaColumnOffset
    clc
    adc OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$12
    jsr MariaReadBelow
    and #$24
    beq @clear
    rts
@clear:
    inx
    cpx #$03
    bne @next
    rts

; @original MariaLadderCheck 6D:BB9E
; WHAT IT DOES: RichterLadderCheck in Maria's player overlay (01DD), the same bytes.
; HOW: The section's camera mode settles it in two cases; low on the screen it cannot be (one word compare of OBJ_Y with $00B0: C identical, A is dead). The terrain read is TerrainTileRead (the original's vector to it). 16-bit: the offset word zTemp10-11 is set to $0018 and moved by one word add of $FFF8; its low byte alone steps by 8 (the carry out is tested).
; Entry, exit: as RichterLadderCheck.
MariaLadderCheck:
    .a8
    .i8
    lda CameraMode
    cmp #$01
    beq @no
    lda CameraMode
    cmp #$18
    beq @yes
    rep #$20
    .a16
    lda OBJ_Y
    cmp #$00B0                  ; the original: high byte not 0, or low byte $B0 or more
    sep #$20
    .a8
    bcs @no
    rep #$20
    .a16
    lda #$0018
    sta <zTemp10                ; the offset word
    sep #$20
    .a8
    jsr MariaLadderPoint
    bne @no
    CALL TerrainTileRead
    and #$01
    bne @no
    bra @step
@look:
    jsr MariaLadderPoint
    bne @no
    CALL TerrainTileRead
    and #$01
    bne @found
@step:
    lda #$08
    clc
    adc <zTemp10
    sta <zTemp10
    bcs @no
    bra @look
@found:
    rep #$20
    .a16
    lda <zTemp10
    clc
    adc #$FFF8                  ; the offset less 8, one word add
    sta <zTemp10
    sep #$20
    .a8
    jsr MariaLadderPoint
    CALL TerrainTileRead
    and #$05
    beq @yes
    bra @no
@yes:
    sec
    rts
@no:
    clc
    rts

; @original MariaLadderPoint 6D:BBFD
; WHAT IT DOES: RichterLadderPoint in Maria's player overlay (01DD), the same bytes.
; HOW: Two 16-bit runs: the point's X (his low byte, high byte 0) and Y (his Y plus the offset in zTemp10-11, one word add: C and V are the original's; the Y high byte is reloaded by XBA for the exit's A, N and Z).
; Entry, exit: as RichterLadderPoint.
MariaLadderPoint:
    .a8
    .i8
    rep #$20
    .a16
    lda OBJ_X
    and #$00FF
    sta <zTemp00                ; the point's X: his low byte, high byte 0
    lda OBJ_Y
    clc
    adc <zTemp10
    sta <zTemp02                ; the point's Y: his Y plus the offset, one word add
    sep #$20
    .a8
    xba                         ; A the point's Y high byte, N and Z from it (C and V are the add's)
    rts
