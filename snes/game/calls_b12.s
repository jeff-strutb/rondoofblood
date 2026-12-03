; calls_b12.s: asm/rondo/object/calls_b12.s converted for the SA-1 (snes/game/CONVENTIONS.md): 17 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export SpitThenLeapByFacing0B4C, ListSoundThenTurnLeap0B4C, FallListThenRest0B4C, LoadHopThenWalk0EC0
.export LoadSoundThenListClear101C, PaceBackAndForth117B, ListStrikeThenState4_117E, ArenaStartOnScreen3_12DA
.export WaveAccumulate12DC, LoadWithArmsAndScript12DD, LoadByArg12DE, TurnQuarter12DE
.export FireTwiceAtStep13_13FB, StartRowByWorkK161C, ListThenThreeShots161D, ListThenBurstSix161E
.export SpitDebrisEvery8_16CB

.segment "CODE"
.a8
.i8

; @disc load scene 5 0 43 45
; @disc ptrs SpitThenLeapByFacing0B4CLists 70:BAA5 2
; @disc bytes List0B4C_BAA9 70:BAA9 9
; @disc bytes List0B4C_BAB2 70:BAB2 9
; @disc bytes SpitThenLeapByFacing0B4CSpeeds 70:BABB 2
; @original SpitThenLeapByFacing0B4C 70:BA73
; WHAT IT DOES: Spits ($BABD) playing the facing's list while OBJ_WORK_E counts, then leaps (secret stage 06's overlay).
; HOW: The calls in turn.
; 16-bit: the frame list pointer zTemp10-11 and the words OBJ_VX, OBJ_VY the routine writes whole (one 16-bit store); a velocity's high
; byte or OBJ_Y's low byte alone is byte data (the original stores that byte only), reached with the slot doubled in Y or X.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
SpitThenLeapByFacing0B4C:
.a8
.i8
    CALL SpawnWithRandom0B4C
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    rep #$20
    .a16
    lda SpitThenLeapByFacing0B4CLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @at0
    ldy OBJ_FACING_LEFT,x
    lda SpitThenLeapByFacing0B4CSpeeds,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    lda #$F9
    sta OBJ_VY+1,y
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc bytes ListSoundThenTurnLeap0B4CSpeeds 70:BDB7 2
; @disc bytes List0B4C_BD57 70:BD57 45
; @original ListSoundThenTurnLeap0B4C 70:BD22
; WHAT IT DOES: Plays the list at $BD57 with sound $19 at frame $3E; then faces the player and starts walking (secret stage 06's overlay).
; HOW: The calls in turn.
; 16-bit: the frame list pointer zTemp10-11 and the words OBJ_VX, OBJ_VY the routine writes whole (one 16-bit store); a velocity's high
; byte or OBJ_Y's low byte alone is byte data (the original stores that byte only), reached with the slot doubled in Y or X.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListSoundThenTurnLeap0B4C:
.a8
.i8
    CALL FallToGroundAt98
    rep #$20
    .a16
    lda #.loword(List0B4C_BD57)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$3E
    bne @at1
    lda #$19
    CALL VecSoundCommand
    rts
@at0:
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    tay
    lda ListSoundThenTurnLeap0B4CSpeeds,y
    xba
    txa
    asl a
    tay
    lda #$00
    rep #$20
    .a16
    sta OBJ_VX,y
    sep #$20
    .a8
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @disc bytes List0B4C_BE1A 70:BE1A 13
; @original FallListThenRest0B4C 70:BDE5
; WHAT IT DOES: Every fourth count falls playing the list at $BE1A; once falling again, stops with no hit box (secret stage 06's overlay).
; HOW: The calls in turn.
; 16-bit: the frame list pointer zTemp10-11 and the words OBJ_VX, OBJ_VY the routine writes whole (one 16-bit store); a velocity's high
; byte or OBJ_Y's low byte alone is byte data (the original stores that byte only), reached with the slot doubled in Y or X.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
FallListThenRest0B4C:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$03
    bne @at0
    rep #$20
    .a16
    lda #.loword(List0B4C_BE1A)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sep #$20
    .a8
    bmi @at0
    lda #$40
    sta OBJ_WORK_D,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
    .a8
    stz OBJ_HITBOX_ON,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc load stage 9
; @disc bytes LoadHopThenWalk0EC0Speeds 71:DA5B 4
; @disc bytes List0EC0_DA5F 71:DA5F 5
; @original LoadHopThenWalk0EC0 71:DA26
; WHAT IT DOES: Appears hopping with sound $25 and its facing's speed; later walks playing the list at $DA5F (Stage 09's overlay).
; HOW: The calls in turn.
; 16-bit: the frame list pointer zTemp10-11 and the words OBJ_VX, OBJ_VY the routine writes whole (one 16-bit store); a velocity's high
; byte or OBJ_Y's low byte alone is byte data (the original stores that byte only), reached with the slot doubled in Y or X.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadHopThenWalk0EC0:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$25
    CALL VecSoundCommand
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$F5
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadHopThenWalk0EC0Speeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(List0EC0_DA5F)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    JUMP VecApplyVelocityX

; @disc load stage 10
; @disc bytes List101C_BA70 70:BA70 25
; @original LoadSoundThenListClear101C 70:BA3E
; WHAT IT DOES: Appears with sound $13 rising; plays the list at $BA70 and is cleared when it ends (Stage 0A's overlay).
; HOW: The calls in turn.
; 16-bit: the frame list pointer zTemp10-11 and the words OBJ_VX, OBJ_VY the routine writes whole (one 16-bit store); a velocity's high
; byte or OBJ_Y's low byte alone is byte data (the original stores that byte only), reached with the slot doubled in Y or X.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadSoundThenListClear101C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$13
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FD00
    sta OBJ_VY,y
    sep #$20
    .a8
    rts
@at0:
    CALL VecApplyVelocityY
    rep #$20
    .a16
    lda #.loword(List101C_BA70)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at1
    JUMP VecClearObject
@at1:
    rts

; @disc load stage 11
; @disc bytes PaceBackAndForth117BCounts 70:B122 16
; @original PaceBackAndForth117B 70:B199
; WHAT IT DOES: Moves along X counting the word OBJ_WORK_H-G; at zero turns (OBJ_WORK_F) and reloads the count by start argument (Stage 0B's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
PaceBackAndForth117B:
.a8
.i8
    CALL VecApplyVelocityX
    lda OBJ_WORK_H,x
    sec
    sbc #$01
    sta OBJ_WORK_H,x
    lda OBJ_WORK_G,x
    sbc #$00
    sta OBJ_WORK_G,x
    ora OBJ_WORK_H,x
    bne @at0
    lda OBJ_WORK_F,x
    eor #$01
    sta OBJ_WORK_F,x
    lda OBJ_START_ARG,x
    asl a
    tay
    lda PaceBackAndForth117BCounts,y
    sta OBJ_WORK_H,x
    lda PaceBackAndForth117BCounts+1,y
    sta OBJ_WORK_G,x
@at0:
    rts

; @disc bytes ListStrikeThenState4_117ELunges 71:CC1A 2
; @disc bytes List117E_CC1C 71:CC1C 9
; @original ListStrikeThenState4_117E 71:CBE6
; WHAT IT DOES: Plays the list at $CC1C, lunging at frame 7 with sound $1F; when it ends, state 4 (Stage 0B's overlay).
; HOW: The calls in turn.
; 16-bit: the frame list pointer zTemp10-11 and the words OBJ_VX, OBJ_VY the routine writes whole (one 16-bit store); a velocity's high
; byte or OBJ_Y's low byte alone is byte data (the original stores that byte only), reached with the slot doubled in Y or X.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListStrikeThenState4_117E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List117E_CC1C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$07
    bne @at1
    lda #$1F
    CALL VecSoundCommand
    ldy OBJ_FACING_LEFT,x
    lda ListStrikeThenState4_117ELunges,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    CALL ProbeHeightCall117E_2E7
@at1:
    rts
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
    rts

; @original ArenaStartOnScreen3_12DA 70:AF40
; WHAT IT DOES: From screen 3, holds the player until slot $50 reaches state 3; then tile script 6, the event recorded, state on (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ArenaStartOnScreen3_12DA:
.a8
.i8
    lda ScrollXHiScreen
    cmp #$03
    bcc @at0
    lda #$03
    sta OBJ_WORK_E
    lda #$02
    sta PlayerStartPose
    stz OBJ_WORK_F
    lda #$10
    sta <zTemp08
    lda #$26
    sta <zTemp09
    CALL ContactWithPlayer
    lda OBJ_STATE+80
    cmp #$03
    bcc @at0
    lda #$06
    ldy #$00
    CALL VecDrawTileScript
    CALL VecRecordObjectEvent
    inc OBJ_STATE,x
@at0:
    rts

; @original WaveAccumulate12DC 70:BCA8
; WHAT IT DOES: Adds the cosine of OBJ_WORK_G scaled by $C0 into OBJ_WORK_E-F, the angle stepped; a full turn clears the sum (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
WaveAccumulate12DC:
.a8
.i8
    rep #$20
    .a16
    lda #$00C0
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_G,x
    CALL VecScaleByCosine
    lda OBJ_WORK_E,x
    xba
    lda OBJ_WORK_F,x
    rep #$20
    .a16
    clc
    adc <zProduct1
    sep #$20
    .a8
    sta OBJ_WORK_F,x
    xba
    sta OBJ_WORK_E,x
    lda OBJ_WORK_G,x
    clc
    adc #$04
    sta OBJ_WORK_G,x
    bcc @at0
    stz OBJ_WORK_E,x
    stz OBJ_WORK_F,x
@at0:
    rts

; @original LoadWithArmsAndScript12DD 71:C3E4
; WHAT IT DOES: Loads with kind $32 and $33 objects in slots $11 and $12, list channel $83 and script $8F (Stage 0C's overlay).
; HOW: The calls in turn.
; 16-bit: the frame list pointer zTemp10-11 and the words OBJ_VX, OBJ_VY the routine writes whole (one 16-bit store); a velocity's high
; byte or OBJ_Y's low byte alone is byte data (the original stores that byte only), reached with the slot doubled in Y or X.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadWithArmsAndScript12DD:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$A4
    sta OBJ_Y,y
    ldy #$11
    CALL VecClearObjectInY
    lda #$32
    CALL VecStartObjectAtPlace
    iny
    CALL VecClearObjectInY
    lda #$33
    CALL VecStartObjectAtPlace
    phx
    lda #$83
    ldx #$05
    CALL VecStartListChannelKind2
    lda #$8F
    ldx #$04
    CALL VecStartScriptSlotKind1
    plx
    lda #$30
    sta OBJ_WORK_F,x
    rts

; @disc load stage 12
; @disc bytes LoadByArg12DEAngles 71:C8E0 16
; @disc bytes LoadByArg12DETurns 71:C8F0 2
; @disc bytes LoadByArg12DESpeeds 71:C8F2 32
; @disc bytes LoadByArg12DECounts 71:C912 16
; @original LoadByArg12DE 71:C8AD
; WHAT IT DOES: Loads 16 dots up with angle and speed from tables by the start argument (Stage 0C's overlay).
; HOW: The calls in turn.
; 16-bit: the frame list pointer zTemp10-11 and the words OBJ_VX, OBJ_VY the routine writes whole (one 16-bit store); a velocity's high
; byte or OBJ_Y's low byte alone is byte data (the original stores that byte only), reached with the slot doubled in Y or X.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadByArg12DE:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$F0
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    ldy OBJ_START_ARG,x
    lda LoadByArg12DECounts,y
    sta OBJ_WORK_E,x
    lda LoadByArg12DEAngles,y
    ldy OBJ_WORK_I,x
    clc
    adc LoadByArg12DETurns,y
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    asl a
    tay
    lda LoadByArg12DESpeeds+1,y
    sta OBJ_WORK_F,x
    lda LoadByArg12DESpeeds,y
    sta OBJ_WORK_G,x
    rts

; @original TurnQuarter12DE 71:C927
; WHAT IT DOES: Moves at angle OBJ_WORK_D turning toward the half-turn OBJ_WORK_I names; there, the state on (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
TurnQuarter12DE:
.a8
.i8
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_I,x
    eor #$01
    ror a
    ror a
    and #$80
    pha
    sta <zTemp02
    lda #$01
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    pla
    cmp OBJ_WORK_D,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original FireTwiceAtStep13_13FB 70:B4A7
; WHAT IT DOES: At animation step $13: at timer $30 a kind $40 object in slot $12, at $10 a kind $3F in slot $11, each with sound $46 (secret stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
FireTwiceAtStep13_13FB:
.a8
.i8
    lda OBJ_ANIM_STEP,x
    cmp #$13
    bne @at0
    lda OBJ_ANIM_TIMER,x
    cmp #$10
    beq @at1
    cmp #$30
    bne @at0
    lda #$46
    CALL VecSoundCommand
    ldy #$12
    CALL VecClearObjectInY
    lda #$40
    CALL VecStartObjectAtPlace
@at0:
    rts
@at1:
    lda #$46
    CALL VecSoundCommand
    ldy #$11
    CALL VecClearObjectInY
    lda #$3F
    CALL VecStartObjectAtPlace
    rts

; @disc load stage 14
; @disc bytes StartRowByWorkK161CRanges 70:BDEE 4
; @original StartRowByWorkK161C 70:BDB9
; WHAT IT DOES: Starts kind $51 objects numbered over the range OBJ_WORK_K names, then clears itself (Stage 0E's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
StartRowByWorkK161C:
.a8
.i8
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda OBJ_WORK_K,x
    asl a
    tay
    lda StartRowByWorkK161CRanges,y
    sta <zTemp00
    lda StartRowByWorkK161CRanges+1,y
    sta <zTemp01
@at1:
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$51
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda <zTemp00
    sta OBJ_START_ARG,y
    inc <zTemp00
    lda <zTemp00
    cmp <zTemp01
    bcc @at1
@at0:
    JUMP VecClearObject

; @disc bytes List161D_C238 71:C238 11
; @original ListThenThreeShots161D 71:C2A3
; WHAT IT DOES: Plays the list at $C238; then kind $4C shots in slots $12 to $14 with sound $2E each, state 2 (Stage 0E's overlay).
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenThreeShots161D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List161D_C238)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    ldy #$12
@at1:
    CALL VecClearObjectInY
    lda #$4C
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    phy
    lda #$2E
    CALL VecSoundCommand
    ply
    iny
    cpy #$15
    bcc @at1
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @disc bytes List161E_C86A 71:C86A 21
; @original ListThenBurstSix161E 71:C835
; WHAT IT DOES: Plays the list at $C86A; then sound $88, six numbered kind $4F objects, and cleared (Stage 0E's overlay).
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenBurstSix161E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List161E_C86A)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$88
    CALL VecSoundCommand
    stz <zTemp00
@at2:
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$4F
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda <zTemp00
    sta OBJ_START_ARG,y
    inc <zTemp00
    lda <zTemp00
    cmp #$06
    bcc @at2
@at1:
    JUMP VecClearObject
@at0:
    rts

; @original SpitDebrisEvery8_16CB 70:B1C2
; WHAT IT DOES: Every eighth count of OBJ_WORK_J throws a kind $9C object at random speeds with sound $13 (secret stage 0E's overlay).
; HOW: The calls in turn.
; 16-bit: the frame list pointer zTemp10-11 and the words OBJ_VX, OBJ_VY the routine writes whole (one 16-bit store); a velocity's high
; byte or OBJ_Y's low byte alone is byte data (the original stores that byte only), reached with the slot doubled in Y or X.
; Entry: X object. Exit: as the last call, compare or load left them.
SpitDebrisEvery8_16CB:
.a8
.i8
    lda OBJ_WORK_J,x
    and #$07
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$9C
    CALL VecStartObjectAtPlace
    SXY_KEEP
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    pha
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$20
    pha
    phx
    txa
    asl a
    tax
    lda 2,s
    sta OBJ_VY+1,x
    lda 3,s
    sta OBJ_VX+1,x
    plx
    pla
    pla
    CALL VecApplyVelocity
    SXY_KEEP
    lda #$13
    CALL VecSoundCommand
@at0:
    rts

