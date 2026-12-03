; Object calls, calls_b26: asm/rondo/object/calls_b26.s converted for the SA-1 (8 routines).
.p816
.include "state.inc"
.include "huc.inc"
.export SinkOnWater09EB, LoadAtSideWithPartner0EBD, BurstIntoSix0EBE, RiseSwayThenGo0F6D, CarrierPlatform117B, PlatformCarry12DD
.export SeekingOrb13FD, SpitThenRest161B

.segment "CODE"
.a8
.i8

; @original SinkOnWater09EB 70:B2AD
; WHAT IT DOES: Carries the player up while rising out of the water; at Y $A4: sound $A3, the water effects off, state on.
; HOW: The calls in turn. Converted: the words (OBJ_X, OBJ_VX, OBJ_VY, OBJ_Y when whole, the ScaleBy values zTemp00-01, the pushes zPushX, the list pointer zTemp10-11) as 16-bit,
; a byte stored alone (a high or a low byte the original touches by itself) as an 8-bit access by the slot doubled in Y or X; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc load scene 5 0 37 39
; @disc bytes Frames09EB_31C 70:B31C 16
SinkOnWater09EB:
.a8
.i8
    lda #$20
    sta <zTemp08
    lda #$2C
    sta <zTemp09
    CALL ContactWithPlayer
    bcc @at0
    dec OBJ_Y+0
    dec OBJ_Y+0
@at0:
    lda <zPlayerPush
    and #$F9
    sta <zPlayerPush
    CALL PickWaterLevel
    rep #$20
    .a16
    lda #.loword(Frames09EB_31C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL SpawnEveryFew09EB_3C4
    CALL VecApplyVelocityY
    lda OBJ_WORK_G,x
    and #$01
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$2F
    CALL VecStartObjectAtPlace
@at1:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_Y,y
    cmp #$00A4
    sep #$20
    .a8
    bcs @at2
    lda #$40
    sta OBJ_WORK_L,x
    lda #$A3
    CALL VecSoundCommand
    txa
    asl a
    tay
    lda #$A4
    sta OBJ_Y,y
    lda #$03
    sta OBJ_WORK_C,x
    stz LevelYHi
    stz RasterWaterWanted
    stz <zRasterEffect
    stz <zRasterArg
    stz OBJ_WORK_I,x
    inc OBJ_STATE,x
@at2:
    rts

; @original LoadAtSideWithPartner0EBD 71:C484
; WHAT IT DOES: Loads at one side of the screen with a kind $2D partner in the next slot; with that slot taken, gone.
; HOW: The calls in turn. Converted: the words (OBJ_X, OBJ_VX, OBJ_VY, OBJ_Y when whole, the ScaleBy values zTemp00-01, the pushes zPushX, the list pointer zTemp10-11) as 16-bit,
; a byte stored alone (a high or a low byte the original touches by itself) as an 8-bit access by the slot doubled in Y or X; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes LoadAtSideWithPartner0EBDSides 71:C4F2 16
; @disc bytes LoadAtSideWithPartner0EBDHeights 71:C4FA 8
LoadAtSideWithPartner0EBD:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_X+0
    cmp #$C0
    bcs @at0
    cmp #$40
    bcc @at0
    CALL VecNextRandom
    bra @at1
@at0:
    lda OBJ_X+0
    rol a
    rol a
@at1:
    and #$01
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadAtSideWithPartner0EBDSides,y
    sta OBJ_X,x
    lda LoadAtSideWithPartner0EBDSides+2,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecNextRandom
    and #$07
    tay
    lda LoadAtSideWithPartner0EBDHeights,y
    xba
    txa
    asl a
    tay
    xba
    rep #$20
    .a16
    and #$00FF
    sta OBJ_Y,y
    sep #$20
    .a8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    txa
    inc a
    tay
    lda OBJ_KIND,y
    beq @at2
    JUMP VecClearObject
@at2:
    CALL VecClearObjectInY
    lda #$2D
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    txa
    sta OBJ_START_ARG,y
    tya
    sta OBJ_WORK_F,x
    rts

; @original BurstIntoSix0EBE 71:CD08
; WHAT IT DOES: From frame $41 pops off by the facing; then breaks into six kind $3A pieces and goes.
; HOW: The calls in turn. Converted: the words (OBJ_X, OBJ_VX, OBJ_VY, OBJ_Y when whole, the ScaleBy values zTemp00-01, the pushes zPushX, the list pointer zTemp10-11) as 16-bit,
; a byte stored alone (a high or a low byte the original touches by itself) as an 8-bit access by the slot doubled in Y or X; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes BurstIntoSix0EBEPops 71:CB53 4
; @disc bytes BurstIntoSix0EBEPieces 71:CD74 48
BurstIntoSix0EBE:
.a8
.i8
    lda OBJ_FRAME,x
    cmp #$41
    bcc @at0
    sec
    sbc #$41
    tay
    lda BurstIntoSix0EBEPops,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    lda #$20
    sta OBJ_VY+1,y
    lda OBJ_FACING_LEFT,x
    beq @at1
    CALL VecNegateVelocityX
@at1:
    CALL VecApplyVelocity
@at0:
    CLY_KEEP
@at3:
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$3A
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    stx <zClimbStepBefore
    lda <zBurstCount
    asl a
    asl a
    asl a
    tax
    lda BurstIntoSix0EBEPieces,x
    sta OBJ_WORK_D,y
    lda BurstIntoSix0EBEPieces+1,x
    sta OBJ_WORK_E,y
    rep #$20
    .a16
    lda BurstIntoSix0EBEPieces+2,x
    xba
    pha
    lda BurstIntoSix0EBEPieces+4,x
    xba
    pha
    sep #$20
    .a8
    tya
    asl a
    tax
    rep #$20
    .a16
    pla
    sta OBJ_VY,x
    pla
    sta OBJ_VX,x
    sep #$20
    .a8
    ldx <zClimbStepBefore
    ldy <zBurstCount
    iny
    cpy #$06
    bcc @at3
@at2:
    JUMP VecClearObject

; @original RiseSwayThenGo0F6D 71:C382
; WHAT IT DOES: Rises swaying to Y $C4, then waits $10 counts and goes.
; HOW: The calls in turn. Converted: the words (OBJ_X, OBJ_VX, OBJ_VY, OBJ_Y when whole, the ScaleBy values zTemp00-01, the pushes zPushX, the list pointer zTemp10-11) as 16-bit,
; a byte stored alone (a high or a low byte the original touches by itself) as an 8-bit access by the slot doubled in Y or X; routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
RiseSwayThenGo0F6D:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$08
    sta OBJ_SPRITE_SET,x
    lda #$04
    sta OBJ_FRAME,x
    rts
@at0:
    dec a
    beq @lb2
    brl @at1
@lb2:
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp #$C4
    bcs @at2
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_L,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zProduct1
    sta OBJ_VX,y
    lda #$0080
    sta OBJ_VY,y
    sep #$20
    .a8
    lda OBJ_WORK_M,x
    clc
    adc #$80
    sta OBJ_WORK_M,x
    lda OBJ_WORK_L,x
    adc #$02
    sta OBJ_WORK_L,x
    CALL VecApplyVelocityX
    CALL VecApplyVelocityY
    rts
@at2:
    txa
    asl a
    tay
    lda #$C4
    sta OBJ_Y,y
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    lda #$10
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
    rts
@at1:
    dec OBJ_WORK_E,x
    bne @at3
    JUMP VecClearObject
@at3:
    rts

; @original CarrierPlatform117B 70:B200
; WHAT IT DOES: A platform: stood on it goes down and carries the player; the player's flags keep it still.
; HOW: The calls in turn. Converted: the words (OBJ_X, OBJ_VX, OBJ_VY, OBJ_Y when whole, the ScaleBy values zTemp00-01, the pushes zPushX, the list pointer zTemp10-11) as 16-bit,
; a byte stored alone (a high or a low byte the original touches by itself) as an 8-bit access by the slot doubled in Y or X; routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
CarrierPlatform117B:
.a8
.i8
    lda RichterColumnHit
    ora RichterColumnHit+1
    ora RichterColumnHit+2
    and #$01
    beq @at0
    stz OBJ_WORK_I,x
    brl @at1
@at0:
    lda OBJ_WORK_D,x
    bne @at2
    lda OBJ_WORK_I,x
    beq @at2
    dec OBJ_WORK_I,x
    rts
@at2:
    lda #$18
    sta <zTemp08
    lda #$1D
    sta <zTemp09
    CALL ContactWithPlayer
    bcc @at1
    lda OBJ_WORK_D,x
    bne @at3
    lda OBJ_LOOP_FLAGS,x
    ora #$01
    sta OBJ_LOOP_FLAGS,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$01C0
    sta OBJ_VY,y
    sep #$20
    .a8
    lda OBJ_Y,y
    inc a
    sta OBJ_Y,y
    inc OBJ_WORK_D,x
    lda #$10
    sta OBJ_WORK_I,x
@at3:
    CALL MoveXWithScrollBand117B
    lda <zPlayerPush
    ora #$30
    sta <zPlayerPush
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    sta <zPushXLo
    sep #$20
    .a8
    rts
@at1:
    lda OBJ_LOOP_FLAGS,x
    and #$FE
    sta OBJ_LOOP_FLAGS,x
    stz OBJ_WORK_D,x
    rts

; @original PlatformCarry12DD 71:C769
; WHAT IT DOES: Stood on carries the player (clearing eight bytes of $7D00); struck, pushes by its speed against the player's.
; HOW: The calls in turn. Converted: the words (OBJ_X, OBJ_VX, OBJ_VY, OBJ_Y when whole, the ScaleBy values zTemp00-01, the pushes zPushX, the list pointer zTemp10-11) as 16-bit,
; a byte stored alone (a high or a low byte the original touches by itself) as an 8-bit access by the slot doubled in Y or X; routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
PlatformCarry12DD:
.a8
.i8
    lda #$17
    sta <zTemp08
    lda #$24
    sta <zTemp09
    CALL ContactWithPlayer
    bcs @at0
    lda OBJ_WORK_F,x
    beq @at1
    dec OBJ_WORK_F,x
    rts
@at1:
    lda OBJ_HIT_TAKEN,x
    beq @at2
    lda <zPlayerPush
    ora #$10
    sta <zPlayerPush
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    sec
    sbc OBJ_VX
    sta <zPushXLo
    sep #$20
    .a8
    lda OBJ_STATE,x
    cmp #$03
    bcc @at2
    lda #$08
    sta <zProduct1
    lda #$02
    CALL VecProbeTerrain
    and #$02
    beq @at2
    lda #$02
    sta OBJ_WORK_C,x
    rts
@at0:
    lda <zPlayerPush
    ora #$30
    sta <zPlayerPush
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    sta <zPushXLo
    sep #$20
    .a8
    lda #$03
    sta OBJ_WORK_F,x
    ldy #$2C
    CLA_KEEP
@at3:
    phx
    tyx
    sta f:SaveBuffer,x
    plx                         ; SaveBuffer is in BW-RAM beyond bank 0, long-indexed by X only
    iny
    cpy #$34
    bcc @at3
@at2:
    rts

; @original SeekingOrb13FD 71:C30D
; WHAT IT DOES: Turns toward the player as it moves, for its 16-bit lifetime, pulsing OBJ_WORK_G-H (sound $46 each pulse).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
SeekingOrb13FD:
.a8
.i8
    rep #$20
    .a16
    lda #$01C0
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_J,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    CALL VecAngleToPlayer
    sta <zTemp02
    lda #$01
    sta <zTemp00
    lda OBJ_WORK_J,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_J,x
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    bne @at0
    JUMP VecClearObject
@at0:
    lda OBJ_WORK_F,x
    clc
    adc #$04
    sta OBJ_WORK_F,x
    rep #$20
    .a16
    lda #$0A00
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_K,x
    CALL VecScaleBySine
    lda <zProduct1
    sta OBJ_WORK_H,x
    lda <zProduct2
    clc
    adc #$0B
    sta OBJ_WORK_G,x
    lda OBJ_WORK_K,x
    clc
    adc #$02
    sta OBJ_WORK_K,x
    bcc @at1
    lda #$46
    CALL VecSoundCommand
@at1:
    rts

; @original SpitThenRest161B 70:B4BE
; WHAT IT DOES: Faces and waits for OBJ_WORK_D counts, then spits kind $2F objects (sound 7) every eighth count of OBJ_WORK_E.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc load stage 14
; @disc bytes Frames161B_3AE 70:B3AE 10
SpitThenRest161B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    lda OBJ_WORK_E,x
    and #$1F
    bne @at1
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at1:
    rep #$20
    .a16
    lda #.loword(Frames161B_3AE)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_D,x
    bne @at2
    lda #$89
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at2:
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(Frames161B_3AE)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_D,x
    bne @at3
    dec OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at3:
    lda OBJ_WORK_E,x
    and #$07
    bne @at4
    CALL VecFindFreeSlotFrom30
    bcc @at4
    lda #$07
    CALL VecSoundCommand
    lda #$2F
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
@at4:
    rts
