; enemies_l8_st17: asm/rondo/object/enemies_l8_st17.s converted for the SA-1, every routine of the original. Conventions: snes/game/CONVENTIONS.md;
; the tables the routines read are the disc's, named by the @disc lines at the end and read when the program is built.
; The object table's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are one word a slot, reached by the slot doubled (SLOT2/YKEEP of slot.inc).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export StartRingOfPieces, LoadRecordFlingThenFall, LoadRecordFacingLeftRising, SoundBAAtScreen2
.export PulseWaterLevelAndScatter, LoadRecordThenDrawTileScript2, DrawTileScriptStepsThenScatter
.export ScatterPiecesDownward, ClearWhenHurtThenWait, BossPhasesHurtFallAndTileWrites
.export LoadRecordThenWatchThenDropTwice

.segment "CODE"
.a8
.i8

; @original StartRingOfPieces 70:AB9F
; WHAT IT DOES: For the numbers 0 to $17 starts an object of type $28 in a free slot of $20 to $3F at the object's
; place and gives it the seven bytes of the eight byte row of the table at $ABE8: OBJ_WORK_D, X speed high, Y speed
; high, OBJ_WORK_F, OBJ_WORK_G, OBJ_WORK_H and OBJ_WORK_I; it stops when no slot is free.
; HOW: A loop of FindFreeSlotFrom20, StartObjectAtPlace, a table read by the number times 8, stores. zD9 and zDA keep
; their address form until they have names. The 65816 form: the object's VX and VY get only their HIGH byte here (the
; original stores OBJ_VX_HI and OBJ_VY_HI alone), so those two stay 8-bit accesses at the doubled slot; no 16-bit run;
; tables read from the disc (@disc).
; Entry: X object. Exit: as the last instruction that ran.
StartRingOfPieces:
.a8
.i8
    CLY_KEEP
@at1:
    sty <zHitSlot
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$28
    CALL VecStartObjectAtPlace
    stx <zRichterObject
    lda <zHitSlot
    asl a
    asl a
    asl a
    tax
    lda StartRingOfPiecesWorkD,x
    sta OBJ_WORK_D,y
    lda StartRingOfPiecesWorkD+3,x
    sta OBJ_WORK_F,y
    lda StartRingOfPiecesWorkG,x
    sta OBJ_WORK_G,y
    lda StartRingOfPiecesWorkG+1,x
    sta OBJ_WORK_H,y
    lda StartRingOfPiecesWorkG+2,x
    sta OBJ_WORK_I,y
    lda StartRingOfPiecesWorkD+1,x
    pha
    lda StartRingOfPiecesWorkD+2,x
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VY+1,x
    pla
    sta OBJ_VX+1,x
    ldx <zRichterObject
    ldy <zHitSlot
    iny
    cpy #$18
    bcc @at1
@at0:
    rts

; @original LoadRecordFlingThenFall 70:ACA8
; WHAT IT DOES: In state 0 loads the record, moves the object once and takes its speed from OBJ_WORK_F, OBJ_WORK_G,
; OBJ_WORK_H and OBJ_WORK_I, and its frame from OBJ_WORK_D plus $12. Later it falls (ApplyGravityUnlimited) and moves.
; HOW: LoadObjectRecord, ApplyVelocity, four copies, an add, ApplyGravityUnlimited, a tail jump into ApplyVelocity.
; The 65816 form: OBJ_VX and OBJ_VY are each written as one 16-bit word (high byte from OBJ_WORK_F or _H joined to the low
; byte from OBJ_WORK_G or _I through B); Y kept as the original keeps it. The flags at the exit are the add's, as the original's.
; Entry: X object. Exit: as the last instruction that ran.
LoadRecordFlingThenFall:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CALL VecApplyVelocity
    phy
    txa
    asl a
    tay
    lda OBJ_WORK_F,x
    xba
    lda OBJ_WORK_G,x
    rep #$20
    .a16
    sta OBJ_VX,y
    sep #$20
    .a8
    lda OBJ_WORK_H,x
    xba
    lda OBJ_WORK_I,x
    rep #$20
    .a16
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    lda OBJ_WORK_D,x
    clc
    adc #$12
    sta OBJ_FRAME,x
    rts
@at0:
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original LoadRecordFacingLeftRising 70:ACF4
; WHAT IT DOES: Loads the object's record, sets its facing 1, frame $15 and Y speed high $F0.
; HOW: LoadObjectRecord and three stores. The original stores OBJ_VY_HI alone, so it stays an 8-bit access to the high byte
; at the doubled slot (A, Y and C kept as the original leaves them).
; Entry: X object. Exit: A $F0, Y 11, C from the record.
LoadRecordFacingLeftRising:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$01
    sta OBJ_FACING_LEFT,x
    lda #$15
    sta OBJ_FRAME,x
    lda #$F0
    php
    phy
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    ply
    plp
    rts

; @original SoundBAAtScreen2 70:AD07
; WHAT IT DOES: When the scroll's screen byte is 2 plays sound $BA and goes to the next state.
; HOW: A compare, SoundCommand, an INC.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
SoundBAAtScreen2:
.a8
.i8
    lda ScrollXHiScreen
    cmp #$02
    bne @at0
    lda #$BA
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original PulseWaterLevelAndScatter 70:AD17
; WHAT IT DOES: Sets slot 0's OBJ_WORK_E 3, OBJ_WORK_F 0 and the byte at $3BF0 to 2; hands OBJ_WORK_E of this object
; to MaybeSound19AndSpawnPiece and counts it down. When it goes below 0 it sets it $10, plays sound $19, moves in Y
; and advances OBJ_WORK_D; at 4 it draws tile script 1, clears the water level, records the object's event and clears
; itself. Otherwise the water level takes a pair of bytes from the table at $AD6B by the wave counter.
; HOW: MaybeSound19AndSpawnPiece, SoundCommand, ApplyVelocityY, DrawTileScript, RecordObjectEvent, ClearObject. The
; 65816 form: tables read from the disc (@disc).
; Entry: X object, Y kept for the sounds. Exit: as the last instruction that ran. The byte at $3BF0 keeps its address
; form until it has a name.
PulseWaterLevelAndScatter:
.a8
.i8
    lda #$02
    sta PlayerStartPose
    lda #$03
    sta OBJ_WORK_E
    stz OBJ_WORK_F
    lda OBJ_WORK_E,x
    CALL MaybeSound19AndSpawnPiece
    dec OBJ_WORK_E,x
    bpl @at0
    lda #$10
    sta OBJ_WORK_E,x
    lda #$19
    CALL VecSoundCommand
    CALL VecApplyVelocityY
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp #$04
    bcc @at0
    lda #$01
    CLY_KEEP
    CALL VecDrawTileScript
    stz LevelYHi
    stz RasterWaterWanted
    CALL VecRecordObjectEvent
    JUMP VecClearObject
@at0:
    lda <zWaveCounter
    and #$03
    asl a
    tay
    lda PulseWaterLevelAndScatterRasterwaterwanted,y
    sta RasterWaterWanted
    lda PulseWaterLevelAndScatterRasterwaterwanted+1,y
    sta LevelYHi
    rts

; @original LoadRecordThenDrawTileScript2 70:AD8B
; WHAT IT DOES: When bit 0 of zField92 is set the object is cleared; otherwise it loads its record, sets its hit
; offset OBJ_HITBOX_DY $E8 and draws tile script 2.
; HOW: A test, a tail jump into ClearObject, LoadObjectRecord, DrawTileScript.
; Entry: X object. Exit: as DrawTileScript, or the test when the object is cleared. The jump into ClearObject ran in
; no script.
LoadRecordThenDrawTileScript2:
.a8
.i8
    lda <zField92
    and #$01
    beq @at0
    JUMP VecClearObject
@at0:
    CALL VecLoadObjectRecord
    lda #$E8
    sta OBJ_HITBOX_DY,x
    lda #$02
    CLY_KEEP
    CALL VecDrawTileScript
    rts

; @original DrawTileScriptStepsThenScatter 70:ADA3
; WHAT IT DOES: When the object's X high byte is not 0 draws tile script $02 plus OBJ_WORK_D. Otherwise, at 5 hits
; taken, it sets OBJ_INVULN_TIMER $18, draws the next tile script, plays sound $19, scatters pieces
; (ScatterPiecesDownward) and advances OBJ_WORK_D; below 3 steps it takes OBJ_HITBOX_DY and the frame from the table
; at $AE02; at 3 it sets zField92 1, clears OBJ_HITBOX_DY, sets the hit box $10 by $10 and frame $17 and goes to the
; next state.
; HOW: DrawTileScript, SoundCommand, ScatterPiecesDownward, table reads, stores. The 65816 form: the test is of the X word's
; HIGH byte alone (the original loads OBJ_X_HI), an 8-bit access at the doubled slot; Y put back and N Z set from the byte as the
; original's lda sets them; tables read from the disc (@disc).
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
DrawTileScriptStepsThenScatter:
.a8
.i8
    phy
    txa
    asl a
    tay
    lda OBJ_X+1,y
    ply
    ora #$00
    beq @at0
    lda #$02
    clc
    adc OBJ_WORK_D,x
    CLY_KEEP
    JUMP VecDrawTileScript
@at0:
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bne @at1
    lda #$18
    sta OBJ_INVULN_TIMER,x
    lda #$02
    clc
    adc OBJ_WORK_D,x
    inc a
    CLY_KEEP
    CALL VecDrawTileScript
    lda #$19
    CALL VecSoundCommand
    jsr ScatterPiecesDownward
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp #$03
    bcs @at2
    asl a
    tay
    lda DrawTileScriptStepsThenScatterHitboxDy,y
    sta OBJ_HITBOX_DY,x
    lda DrawTileScriptStepsThenScatterHitboxDy+1,y
    sta OBJ_FRAME,x
@at1:
    rts
@at2:
    lda #$01
    sta <zField92
    stz OBJ_HITBOX_DY,x
    lda #$10
    sta OBJ_HITBOX_HALF_W,x
    sta OBJ_HITBOX_HALF_H,x
    lda #$17
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
    rts

; @original ScatterPiecesDownward 70:AE08
; WHAT IT DOES: Moves the object down by its hit offset OBJ_HITBOX_DY, starts up to 8 objects of type $9A in free
; slots of $30 to $3F at its place, each with an X speed from the table at $AE4E by the parity of the count, moved
; once, OBJ_WORK_D 1 and OBJ_WORK_E the count less 1, then moves the object back.
; HOW: An add and a subtract of OBJ_HITBOX_DY on OBJ_Y_LO, a loop of FindFreeSlotFrom30, StartObjectAtPlace and
; ApplyVelocityX with X and Y swapped, a counter in zTemp00. zD9 keeps its address form until it has a name. The 65816
; form: the original adds and subtracts OBJ_HITBOX_DY on the LOW byte of OBJ_Y alone (no carry into the high byte) and stores
; OBJ_VX_HI alone, so those stay 8-bit accesses at the doubled slot (Y, and for the store X, put back; the subtract's flags
; kept to the exit); tables read from the disc (@disc).
; Entry: X object. Exit: as the last instruction that ran.
ScatterPiecesDownward:
.a8
.i8
    SLOT2
    lda OBJ_Y,y
    clc
    adc OBJ_HITBOX_DY,x
    sta OBJ_Y,y
    YKEEP
    lda #$08
    sta <zTemp00
@at1:
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$9A
    CALL VecStartObjectAtPlace
    stx <zRichterObject
    lda <zTemp00
    and #$01
    tax
    lda ScatterPiecesDownwardVxHi,x
    phx
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    plx
    SXY_KEEP
    CALL VecApplyVelocityX
    SXY_KEEP
    ldx <zRichterObject
    lda #$01
    sta OBJ_WORK_D,y
    lda <zTemp00
    dec a
    sta OBJ_WORK_E,y
    dec <zTemp00
    bne @at1
@at0:
    SLOT2
    lda OBJ_Y,y
    sec
    sbc OBJ_HITBOX_DY,x
    sta OBJ_Y,y
    YKEEP
    rts

; @original ClearWhenHurtThenWait 70:AE50
; WHAT IT DOES: When the object has taken 1 to 4 hits: if the player's health zPlayerHealth is $5C plays sound $0B,
; becomes kind $9F with OBJ_WORK_D 3 and state 0; otherwise sets the health $5C and clears itself.
; HOW: Two compares, a compare of the health, SoundCommand, stores, a tail jump into ClearObject.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran. The arm for health $5C ran in no
; script; the draft stops there.
ClearWhenHurtThenWait:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda <zPlayerHealth
    cmp #$5C
    bne @at1
    lda #$0B
    CALL VecSoundCommand
    lda #$9F
    sta OBJ_KIND,x
    lda #$03
    sta OBJ_WORK_D,x
    stz OBJ_STATE,x
@at0:
    rts
@at1:
    lda #$5C
    sta <zPlayerHealth
    JUMP VecClearObject

; @original BossPhasesHurtFallAndTileWrites 70:AEB6
; WHAT IT DOES: A boss in phases. State 0 loads the record. State 1: at 1 to 4 hits records the event and goes to
; state 2; at 5 hits, with the player on the right, takes the X speed 4, OBJ_WORK_D $10, records the event, counts
; OBJ_WORK_F up and goes to state 5. State 2 steps the list at $AF8A and, when it ends, goes to state 3 with
; OBJ_WORK_D $10 and starts list 0 on channel 5. State 3 waits OBJ_WORK_D down, then state 4 with OBJ_WORK_D $40 and
; frame $0F. State 4 counts down, drops one row every eighth frame and writes four tile pairs; at the end it clears
; the object. States 5 on fall: the X speed loses $0034 a frame until OBJ_WORK_D runs out, then state 2.
; HOW: LoadObjectRecord, RecordObjectEvent, SideOfPlayer, StepObjectFrames, StartListChannelKind3, VDC writes,
; ApplyVelocity, ClearObject. The 65816 form: OBJ_VX loses $0034 as one 16-bit subtract (state 5; N Z C V of the subtract are
; not read: DEC OBJ_WORK_D follows); the list pointer in zTemp10 is one 16-bit store; the stores of OBJ_VX_HI and the
; increment of OBJ_Y_LO are of one byte alone in the original and stay 8-bit at the doubled slot; animation lists are tables
; of this file, their pointers native addresses.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran. Everything past state 0 ran
; in no script; the draft stops there and the arms are written from the decoded bytes.
BossPhasesHurtFallAndTileWrites:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    dec a
    bne @at1
    lda OBJ_HIT_TAKEN,x
    beq @at2
    cmp #$05
    bcs @at3
    CALL VecRecordObjectEvent
@at4:
    inc OBJ_STATE,x
    rts
@at3:
    CALL VecSideOfPlayer
    lsr a
    bcs @at4
    SLOT2
    lda #$04
    sta OBJ_VX+1,y
    YKEEP
    lda #$10
    sta OBJ_WORK_D,x
    CALL VecRecordObjectEvent
    inc OBJ_WORK_F,x
    lda #$05
    sta OBJ_STATE,x
    rts
@at1:
    dec a
    bne @at5
    rep #$20
    .a16
    lda #.loword(AnimList_17_AF8A)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at2
    inc OBJ_STATE,x
    lda #$10
    sta OBJ_WORK_D,x
    phx
    lda #$00
    ldx #$05
    CALL VecStartListChannelKind3
    plx
@at2:
    rts
@at5:
    dec a
    bne @LAF24
    dec OBJ_WORK_D,x
    bne @at2
    inc OBJ_STATE,x
    lda #$40
    sta OBJ_WORK_D,x
    lda #$0F
    sta OBJ_FRAME,x
    rts
@LAF24:
    dec a
    bne @at6
    dec OBJ_WORK_D,x
    beq @at7
    lda OBJ_WORK_D,x
    and #$07
    bne @at2
    SLOT2X
    inc OBJ_Y,x
    XKEEP
    lda OBJ_WORK_D,x
    lsr a
    lsr a
    lsr a
    clc
    adc #$C8
    sta OBJ_WORK_E,x
    jsr @at8
    jsr @at8
    jsr @at8
    bra @at8
@at7:
    lda OBJ_WORK_F,x
    beq @at9
@at9:
    JUMP VecClearObject
@at8:
    CALL BossPhasesHurtFallAndTileWritesVdc     ; the video chip's write of OBJ_WORK_E (hardware)
    lda OBJ_WORK_E,x
    clc
    adc #$10
    sta OBJ_WORK_E,x
    rts
@at6:
    CALL VecApplyVelocity
    SLOT2
    rep #$20
    .a16
    lda OBJ_VX,y
    sec
    sbc #$0034
    sta OBJ_VX,y
    sep #$20
    .a8
    YKEEP
    dec OBJ_WORK_D,x
    beq :+
    jmp @at2
:
    lda #$02
    sta OBJ_STATE,x
    rts

; @original LoadRecordThenWatchThenDropTwice 70:AF9D
; WHAT IT DOES: In state 0 loads the record. State 1 looks for an object of kind $24 in slots $10 to $2E; when it is
; in frame $11, at X low $B8 or more on the first screen, and the player's X low is $C0 or more, the object goes to
; state 2. State 2: its Y speed gains $0020 a frame and it moves; at Y low $BC it stops, takes Y speed high $FE, plays
; sound $2C and goes to state 3. State 3 does the same fall until its Y high byte is not 0, then goes to state 4.
; HOW: LoadObjectRecord, a search, compares, 16-bit adds in memory, ApplyVelocity, SoundCommand. The 65816 form: the two 16-bit adds
; of $0020 into OBJ_VY are one 16-bit add each (the carry into the high byte is the word add's; C, V, N are the add's and
; are not read before ApplyVelocity); OBJ_VY := $FE00 is one 16-bit store; the found object's X low byte >= $B8 with high byte 0
; is one 16-bit subtract and compare (C only is read); the compares of OBJ_Y_LO and slot 0's OBJ_X_LO and the tests of the high
; byte of OBJ_Y alone stay 8-bit.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran. Everything past state 0 ran in no
; script; the draft stops there and the arms are written from the decoded bytes.
LoadRecordThenWatchThenDropTwice:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    dec a
    bne @at1
    ldy #$10
@at3:
    lda OBJ_KIND,y
    cmp #$24
    bne :+
    jmp @at2
:
    iny
    cpy #$2F
    bne @at3
@at6:
    rts
@at1:
    dec a
    bne @at4
    SLOT2
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0020
    sta OBJ_VY,y
    sep #$20
    .a8
    YKEEP
@at5:
    CALL VecApplyVelocity
    SLOT2
    lda OBJ_Y,y
    YKEEP
    cmp #$BC
    bcc @at6
    SLOT2
    rep #$20
    .a16
    lda #$FE00
    sta OBJ_VY,y
    sep #$20
    .a8
    YKEEP
    lda #$2C
    CALL VecSoundCommand
    inc OBJ_STATE,x
    rts
@at4:
    dec a
    bne @at6
    SLOT2
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0020
    sta OBJ_VY,y
    sep #$20
    .a8
    YKEEP
@at7:
    CALL VecApplyVelocity
    SLOT2
    lda OBJ_Y+1,y
    YKEEP
    ora #$00
    bne :+
    jmp @at6
:
    inc OBJ_STATE,x
    rts
@at2:
    lda OBJ_FRAME,y
    cmp #$11
    beq :+
    jmp @at6
:
    phx
    tya
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X,x
    sec
    sbc #$00B8
    cmp #$0048
    sep #$20
    .a8
    plx
    bcc :+
    jmp @at6
:
    lda OBJ_X
    cmp #$C0
    bcs :+
    jmp @at6
:
    inc OBJ_STATE,x
    rts

; ---- The disc's tables this file reads (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 23
; @disc bytes StartRingOfPiecesWorkD 70:ABE8 192
; @disc bytes StartRingOfPiecesWorkG 70:ABEC 188
; @disc bytes PulseWaterLevelAndScatterRasterwaterwanted 70:AD6B 8
; @disc bytes DrawTileScriptStepsThenScatterHitboxDy 70:AE02 6
; @disc bytes ScatterPiecesDownwardVxHi 70:AE4E 2
; @disc bytes AnimList_17_AF8A 70:AF8A 19
