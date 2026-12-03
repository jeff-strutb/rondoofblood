; asm/rondo/object/calls_b48.s converted for the SA-1: object routines of the stage overlays (see each routine's header).
; Conventions: snes/game/CONVENTIONS.md; macros: huc.inc, slot.inc, batch1.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export LeapFromPlayer0F6D, ShedAndBurst0F6D, MapThenFadeB10BD, MapThenFade10BD, ScrollStepInBanks13EE, StepThenBank8_13EE
.export LoadLevelStream13EE, HomeBesidePlayer13FC, LoadScatterByArg18DC, LoadThenList18DC_54D, ShadeToGauge18DD

.segment "CODE"
.a8
.i8


; @original LeapFromPlayer0F6D 71:C164
; WHAT IT DOES: Leaps from the player, lands, then slides to a stop and hops.
; HOW: The calls in turn.
; OBJ_VY and OBJ_VX are set by 16-bit stores ($FDC0, $0140, 0); the drag is one 16-bit add of a table word to OBJ_VX (C, V, N as the original; Z and A differ: A is made the sum's high byte again by XBA, Z is read from the 16-bit test of OBJ_VX, which SEP keeps).
; PORT: the words of a slot are 16-bit (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 61 63
; @disc bytes LeapFromPlayer0F6DDrag 71:C222 4
LeapFromPlayer0F6D:
.a8
.i8
    lda OBJ_SUBSTATE,x
    beq :+
    jmp LeapFromPlayer0F6D_at0
:
LeapFromPlayer0F6D_enter:      ; the original's LeapFromPlayer0F6D+5 ($C169)
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda #$05
    sta OBJ_WORK_D,x
    CALL ClearAnimationThenStepListC585
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FDC0
    sta OBJ_VY,y
    lda #$0140
    sta OBJ_VX,y
    sep #$20
.a8
    lda OBJ_FACING_LEFT,x
    beq LeapFromPlayer0F6D_at1
    CALL VecNegateVelocityX
LeapFromPlayer0F6D_at1:
    inc OBJ_SUBSTATE,x
    rts
LeapFromPlayer0F6D_at0:
    dec a
    beq :+
    jmp LeapFromPlayer0F6D_at2
:
    CALL StepListByNumberTableC585
    CALL StepSideOffsetProbe0F6D
    bcc LeapFromPlayer0F6D_at3
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
.a8
LeapFromPlayer0F6D_at3:
    CALL MoveFallLand0F6D
    bcc LeapFromPlayer0F6D_at4
    lda #$06
    sta OBJ_WORK_D,x
    CALL ClearAnimationThenStepListC585
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0140
    sta OBJ_VX,y
    sep #$20
.a8
    lda OBJ_FACING_LEFT,x
    beq LeapFromPlayer0F6D_at5
    CALL VecNegateVelocityX
LeapFromPlayer0F6D_at5:
    inc OBJ_SUBSTATE,x
LeapFromPlayer0F6D_at4:
    rts
LeapFromPlayer0F6D_at2:
    CALL StepListByNumberTableC585
    bne :+
    jmp LeapFromPlayer0F6D_at6
:
    CALL VecApplyVelocityX
    CALL StepSideOffsetProbe0F6D
    bcc LeapFromPlayer0F6D_at7
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
.a8
LeapFromPlayer0F6D_at7:
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VX,y
    sep #$20
.a8
    bne :+
    jmp LeapFromPlayer0F6D_at8
:
    lda OBJ_VX+1,y
    sta <zTemp00
    lda OBJ_FACING_LEFT,x
    asl a
    phy
    tay
    rep #$20
.a16
    lda LeapFromPlayer0F6DDrag,y
    ply
    clc
    adc OBJ_VX,y
    sta OBJ_VX,y
    sep #$20
.a8
    xba
    eor <zTemp00
    and #$80
    beq LeapFromPlayer0F6D_at8
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
.a8
LeapFromPlayer0F6D_at8:
    rts
LeapFromPlayer0F6D_at6:
    stz OBJ_SPRITE_ATTR,x
    lda #$60
    sta OBJ_INVULN_TIMER,x
    JUMP FaceHopStateTen0F6C

; @original ShedAndBurst0F6D 71:C226
; WHAT IT DOES: Leaps, sheds pieces while its list plays, then dissolves into a kind $22 in slot $16.
; HOW: The calls in turn.
; OBJ_VX is cleared by a 16-bit store; the two speeds of the started object set only a high byte (8-bit, X doubled and put back: Y holds the other slot there).
; PORT: the words of a slot are 16-bit (the slot doubled in Y); routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; The point's step zTemp08-09 = $3C00 is one 16-bit store (A, N, Z differ; the next load sets them).
; Entry: X object. Exit: no caller reads a register after it.
ShedAndBurst0F6D:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    jmp LeapFromPlayer0F6D_enter
@at0:
    dec a
    bne @at1
    CALL StepListByNumberTableC585
    CALL StepSideOffsetProbe0F6D
    bcc @at2
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
.a8
@at2:
    CALL MoveFallLand0F6D
    bcc @at3
    lda #$07
    sta OBJ_WORK_D,x
    CALL ClearAnimationThenStepListC585
    inc OBJ_SUBSTATE,x
    lda #$D5
    CALL VecSoundCommand
@at3:
    rts
@at1:
    dec a
    beq :+
    jmp @at4
:
    CALL StepListByNumberTableC585
    beq @at5
    TST_KEEP $03, <zWaveCounter
    bne @at6
    CALL VecFindFreeSlotFrom20
    bcc @at6
    lda #$9B
    CALL VecStartObjectAtPlace
    SXY_KEEP
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$07
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    plx
    CALL VecApplyVelocityX
    CALL VecNextRandom
    and #$0F
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocityY
    SXY_KEEP
    CALL VecFindFreeSlotFrom30
    bcc @at6
    lda #$AF
    CALL VecStartObjectAtPlace
@at6:
    rts
@at5:
    CLA_KEEP
    sta OBJ_WORK_P+80
    lda #$40
    sta OBJ_WORK_O+80
    inc OBJ_SUBSTATE,x
    rts
@at4:
    lda OBJ_WORK_O+80
    cmp #$10
    bcc @at7
    TST_KEEP $0F, <zWaveCounter
    bne @at7
    CALL VecFindFreeSlotFrom20
    bcc @at7
    lda #$AF
    CALL VecStartObjectAtPlace
@at7:
    phx
    rep #$20
.a16
    lda #$3C00
    sta <zTemp08
    sep #$20
.a8
    ldx #$03
@at8:
    lda OBJ_WORK_P+80
    sta <zTemp0F
    CALL DeathPointStep0F6D
    bne @at8
    lda <zTemp0F
    sta OBJ_WORK_P+80
    dec OBJ_WORK_O+80
    bne @at9
    plx
    ldy #$16
    CALL VecClearObjectInY
    lda #$22
    CALL VecStartObjectAtPlace
    JUMP VecClearObject
@at9:
    plx
    rts

; @original MapThenFadeB10BD 6B:80BF
; WHAT IT DOES: The routine at $80B7, then on into the effect fade at $A41D.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: nothing. Exit: the fade tail's.
MapThenFadeB10BD:
.a8
.i8
    CALL MapOverlayBank7
    JUMP CameraStep10C5

; @original MapThenFade10BD 6B:80C5
; WHAT IT DOES: The routine at $80B7, then on into the effect fade at $A3F7.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: nothing. Exit: the fade tail's.
MapThenFade10BD:
.a8
.i8
    CALL MapOverlayBank7
    JUMP ClearScrollSpeedsB

; @original ScrollStepInBanks13EE 6B:8A36
; WHAT IT DOES: Maps bank 8's pair then the stage's own and steps the object stream.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: nothing. Exit: StreamScrollStep's.
ScrollStepInBanks13EE:
.a8
.i8
    ; the original maps bank 8's pair, then the stage's own pair (StageBankPair13EE), into MPR5 and MPR6: bank mapping, hardware, not converted
    CALL VecStreamScrollStep
    rts

; @original StepThenBank8_13EE 6B:8A4F
; WHAT IT DOES: Steps the stream, maps bank 8's pair and goes to $A000.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: nothing. Exit: the stage entry's.
StepThenBank8_13EE:
.a8
.i8
    jsr ScrollStepInBanks13EE
    ; the original maps bank 8's pair (the objects' overlay) into MPR5 and MPR6: bank mapping, hardware, not converted
    JUMP ObjRun13F9                 ; the original's StageEntry13EE ($A000 of the objects' overlay)

; @original LoadLevelStream13EE 6B:8A5F
; WHAT IT DOES: Clears the enemies, takes the level's stream by zField83 (clearing the events if asked), walks it and steps.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: nothing. Exit: the stage entry's.
; @disc load scene 5 0 76 78
; @disc bytes LevelStreams13EE 6B:9F7E 8
LoadLevelStream13EE:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda LevelStreams13EE,y
    sta LevelStreamLo
    lda LevelStreams13EE+1,y
    sta LevelStreamHi
    lda LevelStreams13EE+2,y
    sta LevelAxis
    lda LevelStreams13EE+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    ; the original maps bank 8's pair, then the stage's own pair (StageBankPair13EE), into MPR5 and MPR6: bank mapping, hardware, not converted
    CALL VecStreamFullWalk
    jmp StepThenBank8_13EE

; @original HomeBesidePlayer13FC 70:BD86
; WHAT IT DOES: Flies toward a point beside the player as its list plays; after OBJ_WORK_I rounds goes to state 2.
; HOW: The calls in turn.
; The point (zTemp08-09: slot 0's OBJ_X plus a table word; zTemp0A-0B = $0048) is made by 16-bit add and store; A, Z differ and VecAngleToPoint does not read them.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object, Y (it reaches a sound). Exit: no caller reads a register after it.
; @disc load scene 5 0 76 78
; @disc bytes HomeBesidePlayer13FCSides 70:BE18 4
; @disc load scene 5 0 76 78
; @disc bytes List_13FC_BE1C 70:BE1C 71
HomeBesidePlayer13FC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List_13FC_BE1C)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    dec OBJ_WORK_I,x
    bne @at0
    stz <zRasterEffect
    stz <zRasterArg
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at0:
    lda OBJ_FRAME,x
    cmp #$43
    bne @at1
    lda #$49
    CALL VecSoundCommand
@at1:
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda #$03
    sta WorkByteA
    lda #$0C
    sta WorkByteB
    lda #$0E
    sta StreamStepLo
    lda OBJ_WORK_K,x
    rol a
    rol a
    and #$01
    asl a
    tay
    rep #$20
.a16
    clc
    lda OBJ_X
    adc HomeBesidePlayer13FCSides,y
    sta <zTemp08
    lda #$0048
    sta <zTemp0A
    sep #$20
.a8
    CALL VecAngleToPoint
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$F8
    sta OBJ_WORK_D,x
    CALL HomeAroundSlot16_13FC_at51
    rts

; @original LoadScatterByArg18DC 70:BBC2
; WHAT IT DOES: Loads, steps by facing, then moves once at random, more for a non-zero argument.
; HOW: The calls in turn.
; Only high bytes of OBJ_VX and OBJ_VY are set (the low bytes stay, as the original), so these stay 8-bit stores by the slot doubled in Y.
; PORT: the words of a slot are 16-bit (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 16
; @disc bytes LoadScatterByArg18DCSteps 70:BC05 2
LoadScatterByArg18DC:
.a8
.i8
    lda OBJ_STATE,x
    beq :+
    JUMP FlightBeyond18DC
:
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    lda LoadScatterByArg18DCSteps,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    CALL VecApplyVelocityX
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$08
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    lda OBJ_START_ARG,x
    beq @at0
    CALL VecNextRandom
    and #$3F
    sec
    sbc #$20
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    bra @at1
@at0:
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VY+1,y
@at1:
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda #$00
    sta OBJ_VX+1,y
    rts

; @original LoadThenList18DC_54D 70:BD4D
; WHAT IT DOES: Once loaded with argument 0 plays the list at $BD6B and is cleared; else on to $BD76.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 16
; @disc bytes List_18DC_BD6B 70:BD6B 11
LoadThenList18DC_54D:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_START_ARG,x
    beq :+
    JUMP ListBeyond18DC
:
    rep #$20
.a16
    lda #.loword(List_18DC_BD6B)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at1
    JUMP VecClearObject
@at1:
    rts

; @original ShadeToGauge18DD 71:C1EA
; WHAT IT DOES: Moves the 28 marked bytes at $3F90 down, or up while the boss's health is under the gauge, more toward the middle.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
ShadeToGauge18DD:
.a8
.i8
    lda <zWaveCounter
    and #$01
    sta OBJ_WORK_D,x
    lda OBJ_HEALTH+16
    bmi @at0
    cmp BossGaugeShown
    beq @at0
    bcc @at1
@at0:
    ldy #$1B
@at5:
    lda RasterMarks+1,y
    bpl @at2
    tya
    cmp #$0E
    bcc @at3
    sta <zTemp00
    lda #$1B
    sec
    sbc <zTemp00
@at3:
    lsr a
    inc a
    sta <zTemp00
    bcc @at4
    lda OBJ_WORK_D,x
    clc
    adc <zTemp00
    sta <zTemp00
@at4:
    lda RasterMarks+1,y
    sec
    sbc <zTemp00
    and #$7F
    ora #$80
    sta RasterMarks+1,y
@at2:
    dey
    bpl @at5
    rts
@at1:
    ldy #$1B
@at9:
    lda RasterMarks+1,y
    bpl @at6
    tya
    cmp #$0E
    bcc @at7
    sta <zTemp00
    lda #$1B
    sec
    sbc <zTemp00
@at7:
    inc a
    sta <zTemp00
    bcc @at8
    lda OBJ_WORK_D,x
    clc
    adc <zTemp00
    sta <zTemp00
@at8:
    lda RasterMarks+1,y
    clc
    adc <zTemp00
    and #$7F
    ora #$80
    sta RasterMarks+1,y
@at6:
    dey
    bpl @at9
    rts

