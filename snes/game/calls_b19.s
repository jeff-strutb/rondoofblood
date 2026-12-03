; calls_b19.s: asm/rondo/object/calls_b19.s converted for the SA-1 (snes/game/CONVENTIONS.md): 26 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"

.export BlinkThenWakeOther0B4A, ListSpit0B4C, CircleCentre0CAC, SprinkleKind9A0EBC
.export ThrowThenWait0EBE, DiveWhenNear0EBF, FlyTillLevel0EBF, LoadAtRandomSide0EC0
.export BobWhileList10CC, FlyTillLevel117C, LandAnimateByRise117C, CountThenFire12DB
.export RiseToTop12DB, LoadSpreadBySlot12DC, PopThenRise12DE, MoveBounceByTable12DE
.export ListFallThenCrash12DE, StrikeSoundsByStep13FB, ThrowThenWait161C, TossThenBecome9B161C
.export FallDroppingKind9C161D, FallThenGone16CB, SwingThenScript18DB, SwingThenChannel18DB
.export WalkInsideScreen18DC, MarkInPool18DD

.segment "CODE"
.a8
.i8



; @disc load scene 5 0 43 45
; @disc bytes BlinkThenWakeOther0B4AFrames 70:AEB4 2
; @original BlinkThenWakeOther0B4A 70:AE79
; WHAT IT DOES: State 2 blinks for 4 counts; state 3 sets the slot in the start argument to state 2 and goes.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
BlinkThenWakeOther0B4A:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    stz OBJ_FRAME,x
    lda #$04
    sta OBJ_WORK_D,x
    rts
@at0:
    dec a
    bne @at1
@at3:
    rts
@at1:
    dec a
    bne @at2
    lda OBJ_WORK_D,x
    and #$01
    tay
    lda BlinkThenWakeOther0B4AFrames,y
    sta OBJ_FRAME,x
    dec OBJ_WORK_D,x
    bne @at3
    inc OBJ_STATE,x
    rts
@at2:
    lda OBJ_START_ARG,x
    beq @at3
    tay
    lda #$02
    sta OBJ_STATE,y
    JUMP VecClearObject

; @disc bytes List0B4C_B9D5 70:B9D5 7
; @original ListSpit0B4C 70:B99B
; WHAT IT DOES: Runs the list at $B9D5, spitting kind $25 at frame $15; at its end clears it and goes to state 5.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListSpit0B4C:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List0B4C_B9D5)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$15
    bne @at1
    lda #$20
    CALL VecSoundCommand
    ldy #$51
    lda #$25
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    rts
@at0:
    ldy #$51
    CALL VecClearObjectInY
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
@at1:
    rts

; @disc load scene 5 0 49 51
; @disc bytes List0CAC_B8AB 70:B8AB 9
; @original CircleCentre0CAC 70:B8CE
; WHAT IT DOES: Circles the screen's centre at radius $50 by OBJ_WORK_E; at angle $C0 the substate counts on.
; HOW: The calls in turn.
; OBJ_X, OBJ_Y and the speed word zTemp00-01 ($5000) are 16-bit stores; A, N, Z differ and the next load of A sets them (nothing reads them).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
CircleCentre0CAC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List0CAC_B8AB)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0080
    sta OBJ_X,y
    lda #$0070
    sta OBJ_Y,y
    lda #$5000
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    inc OBJ_WORK_E,x
    CALL StartAtCountWithSound0CAC
    lda OBJ_WORK_E,x
    cmp #$C0
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SprinkleKind9A0EBC 70:BABE
; WHAT IT DOES: Sound and load; then each time a kind $9A object scattered 0-15 to the right.
; HOW: The calls in turn.
; OBJ_X gets the unsigned byte added as one 16-bit add (C, V, N as the original; Z and A differ and nothing reads them); Y doubled once.
; Entry: X object. Exit: as the last call, compare or load left them.
SprinkleKind9A0EBC:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$59
    CALL VecSoundCommand
    JUMP VecLoadObjectRecord
@at0:
    CALL VecFindFreeSlotFrom20
    bcc @at1
    lda #$9A
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_D,x
    and #$07
    sta OBJ_WORK_E,y
    lda #$10
    sta OBJ_SPRITE_ATTR,y
    inc OBJ_WORK_D,x
    CALL VecNextRandom
    and #$0F
    pha
    tya
    asl a
    tay
    pla
    rep #$20
.a16
    and #$00FF
    clc
    adc OBJ_X,y
    sta OBJ_X,y
    sep #$20
.a8
@at1:
    rts

; @disc load stage 9
; @disc bytes ThrowThenWait0EBEWaits 71:CC9A 4
; @original ThrowThenWait0EBE 71:CC60
; WHAT IT DOES: Animates, throwing kind $39 at frame $2C; at the list's end (or off the first screen) state 3 with the next wait.
; HOW: The calls in turn.
; OBJ_Y's high byte alone is tested for zero, so it stays an 8-bit read (slot doubled in Y).
; Entry: X object. Exit: as the last call, compare or load left them.
ThrowThenWait0EBE:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @at0
    ldy #$02
    CALL FaceAndAnimate0EBE
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$2C
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$39
    JUMP VecStartObjectAtPlace
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    inc OBJ_WORK_F,x
    lda OBJ_WORK_F,x
    and #$03
    tay
    lda ThrowThenWait0EBEWaits,y
    sta OBJ_WORK_D,x
@at1:
    rts

; @original DiveWhenNear0EBF 71:D15E
; WHAT IT DOES: On screen and within $60 across: dives (state 4, substate 2) with a random time.
; HOW: The calls in turn.
; The high bytes of OBJ_X and OBJ_Y are tested together and OBJ_VY's high byte alone is set (its low byte stays), so these are 8-bit accesses by the slot doubled in Y.
; Entry: X object. Exit: as the last call, compare or load left them.
DiveWhenNear0EBF:
.a8
.i8
    ldy #$00
    CALL FaceAndAnimate0EBF
    txa
    asl a
    tay
    lda OBJ_X+1,y
    ora OBJ_Y+1,y
    bne @at0
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_SCROLL_BAND,x
    and #$80
    sta OBJ_SCROLL_BAND,x
    txa
    asl a
    tay
    lda #$03
    sta OBJ_VY+1,y
    CALL VecNextRandom
    and #$7F
    clc
    adc #$44
    sta OBJ_WORK_J,x
    lda #$04
    sta OBJ_STATE,x
    lda #$02
    sta OBJ_SUBSTATE,x
@at0:
    rts

; @original FlyTillLevel0EBF 71:D3B5
; WHAT IT DOES: Flies until its Y speed levels off (0 or $FFFF) or it is above Y $10; then state 5.
; HOW: The calls in turn.
; OBJ_Y is tested by its halves (high byte zero, low byte at least $10): 8-bit reads. OBJ_VY is tested as a word: zero (one 16-bit load, Z whole) and equal to $FFFF (16-bit compare); SEP keeps Z, so the branches read the 16-bit result.
; Entry: X object. Exit: as the last call, compare or load left them.
FlyTillLevel0EBF:
.a8
.i8
    ldy #$04
    CALL FaceAndAnimate0EBF
    CALL SoundEveryFourthFrame0EBF
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @at0
    lda OBJ_Y,y
    cmp #$10
    bcc @at1
    lda OBJ_WORK_H,x
    and #$01
    bne @at0
    CALL TurnBackAtRandom0EBFStepD2C9
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    sep #$20
.a8
    beq @at1
    rep #$20
.a16
    lda OBJ_VY,y
    cmp #$FFFF
    sep #$20
.a8
    bne @at0
@at1:
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @disc bytes LoadAtRandomSide0EC0Sides 71:DAEB 8
; @disc bytes LoadAtRandomSide0EC0Heights 71:DAF3 4
; @original LoadAtRandomSide0EC0 71:DAB0
; WHAT IT DOES: Loads at one side of the screen, at one of four heights, with that side's speed.
; HOW: The calls in turn.
; OBJ_VX and OBJ_X are each copied from a table word by one 16-bit load and store (X doubled, pushed and pulled back); only OBJ_Y's low byte is set, 8-bit by Y doubled.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAtRandomSide0EC0:
.a8
.i8
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    sta OBJ_WORK_D,x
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
    lda LoadAtRandomSide0EC0Sides,y
    sta OBJ_VX,x
    lda LoadAtRandomSide0EC0Sides+2,y
    sta OBJ_X,x
    sep #$20
.a8
    plx
    CALL VecNextRandom
    and #$03
    tay
    lda LoadAtRandomSide0EC0Heights,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_Y,y
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rts

; @disc load scene 5 0 67 69
; @disc bytes List10CC_B868 70:B868 97
; @original BobWhileList10CC 70:B82D
; WHAT IT DOES: Bobs while its list runs; then starts upward, substate on.
; HOW: The calls in turn.
; The scale ($0030, zTemp00-01), the product word zProduct1-2 copied to OBJ_VY and OBJ_VY = $FC00 are 16-bit; A, N, Z differ and are set again by the next load or call.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
BobWhileList10CC:
.a8
.i8
    rep #$20
.a16
    lda #$0030
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_G,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
.a16
    lda <zProduct1
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocityY
    lda OBJ_WORK_G,x
    clc
    adc #$02
    sta OBJ_WORK_G,x
    rep #$20
.a16
    lda #.loword(List10CC_B868)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FC00
    sta OBJ_VY,y
    sep #$20
.a8
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original FlyTillLevel117C 70:B80E
; WHAT IT DOES: Flies until its Y speed levels off (0 or $FFFF) or it is above Y $10; then state 5.
; HOW: The calls in turn.
; OBJ_Y is tested by its halves (high byte zero, low byte at least $10): 8-bit reads. OBJ_VY is tested as a word: zero (one 16-bit load, Z whole) and equal to $FFFF (16-bit compare); SEP keeps Z, so the branches read the 16-bit result.
; Entry: X object. Exit: as the last call, compare or load left them.
FlyTillLevel117C:
.a8
.i8
    ldy #$04
    CALL StepFramesFacingPlayerD
    CALL SoundEveryFourthFrameC
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @at0
    lda OBJ_Y,y
    cmp #$10
    bcc @at1
    lda OBJ_WORK_H,x
    and #$01
    bne @at0
    CALL HalveSpeeds117B
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    sep #$20
.a8
    beq @at1
    rep #$20
.a16
    lda OBJ_VY,y
    cmp #$FFFF
    sep #$20
.a8
    bne @at0
@at1:
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @disc load stage 11
; @disc bytes List117C_BBC7 70:BBC7 17
; @original LandAnimateByRise117C 70:BB8C
; WHAT IT DOES: Fades its attribute by OBJ_WORK_H, stops on landing, and shows frame $1B falling or the list rising.
; HOW: The calls in turn.
; OBJ_VY's sign is one 16-bit load (N as the original; Z differs, not read: the branch and the code after set A; SEP keeps N).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; The original runs on into FrameOneBWhenFallingElseAnimate from here: its instructions follow (labels @tail, @off).
; Entry: X object. Exit: as the last call, compare or load left them.
LandAnimateByRise117C:
.a8
.i8
    lda OBJ_WORK_H,x
    beq @at0
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    clc
    adc #$8C
    sta OBJ_SPRITE_ATTR,x
    dec OBJ_WORK_H,x
@at0:
    CALL LandOnRowThenDebris117C
    lda #$08
    sta <zProduct1
    CALL VecStopOnLanding
    bcc @tail
    stz OBJ_SUBSTATE,x
    inc OBJ_STATE,x
@tail:
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    sep #$20
.a8
    bmi @t0
    lda #$1B
    sta OBJ_FRAME,x
    rts
@t0:
    rep #$20
.a16
    lda #.loword(List117C_BBC7)
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @disc load stage 12
; @disc bytes List12DB_B168 70:B168 5
; @original CountThenFire12DB 70:B25E
; WHAT IT DOES: Runs the list and $B297; after OBJ_WORK_D counts: script $86, a kind $27 object in slot $40, sound $72, rising, state on.
; HOW: The calls in turn.
; OBJ_VY = $FF80 is one 16-bit store (A, N, Z differ; nothing reads them).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenFire12DB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List12DB_B168)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL SpawnOnOddFrames12DB
    dec OBJ_WORK_D,x
    bne @at0
    phx
    lda #$86
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    ldy #$40
    CALL VecClearObjectInY
    lda #$27
    CALL VecStartObjectAtPlace
    lda #$72
    CALL VecSoundCommand
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FF80
    sta OBJ_VY,y
    sep #$20
.a8
    inc OBJ_STATE,x
@at0:
    rts

; @disc bytes List12DB_B682 70:B682 5
; @original RiseToTop12DB 70:B70B
; WHAT IT DOES: Rises faster each count; at Y $40 stops there and the substate counts on.
; HOW: The calls in turn.
; OBJ_VY -= $0018 is one 16-bit subtract (C, V, N as the original; Z, A differ; the low byte of OBJ_Y is loaded next); OBJ_Y's low byte alone is compared with $40 and set: 8-bit.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
RiseToTop12DB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List12DB_B682)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    CALL RasterWhenLow12DB
    CALL DripWhenLow12DB
    txa
    asl a
    tay
    rep #$20
.a16
    sec
    lda OBJ_VY,y
    sbc #$0018
    sta OBJ_VY,y
    sep #$20
.a8
    lda OBJ_Y,y
    cmp #$40
    bcs @at0
    lda #$40
    sta OBJ_Y,y
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc bytes LoadSpreadBySlot12DCOffsets 70:B91B 26
; @disc bytes LoadSpreadBySlot12DCSpeeds 70:B935 46
; @disc bytes LoadSpreadBySlot12DCWaits 70:B963 12
; @original LoadSpreadBySlot12DC 70:B8E1
; WHAT IT DOES: Loads by the slot from $20: a count, a first displacement, then a speed up or down.
; HOW: The calls in turn.
; The first step stores the high bytes of OBJ_VX and OBJ_VY alone (8-bit, Y doubled); then OBJ_VX is cleared and OBJ_VY copied from a table word by 16-bit stores (X doubled, pushed and pulled back).
; Entry: X object. Exit: as the last call, compare or load left them.
LoadSpreadBySlot12DC:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    sec
    sbc #$20
    tay
    lda LoadSpreadBySlot12DCWaits,y
    sta OBJ_WORK_E,x
    tya
    asl a
    tay
    lda LoadSpreadBySlot12DCOffsets+1,y
    pha
    lda LoadSpreadBySlot12DCOffsets,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    txa
    sec
    sbc #$20
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,x
    lda LoadSpreadBySlot12DCSpeeds,y
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    rts

; @disc bytes List12DE_CA1F 71:CA1F 45
; @original PopThenRise12DE 71:C9E5
; WHAT IT DOES: Loads at a random height below; then rises animated until its list ends.
; HOW: The calls in turn.
; The first speed sets OBJ_VY's high byte alone (8-bit); then OBJ_VY = $FE80 is one 16-bit store (A, N, Z not read after: the routine returns).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
PopThenRise12DE:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$1C
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FE80
    sta OBJ_VY,y
    sep #$20
.a8
    rts
@at0:
    lda #$8C
    sta OBJ_SPRITE_ATTR,x
    CALL VecApplyVelocityY
    rep #$20
.a16
    lda #.loword(List12DE_CA1F)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at1
    JUMP VecClearObject
@at1:
    rts

; @disc bytes MoveBounceByTable12DESpeeds 71:CB81 4
; @original MoveBounceByTable12DE 71:CB48
; WHAT IT DOES: Moves across at the speed OBJ_WORK_E picks, turning round at a wall.
; HOW: The calls in turn.
; OBJ_VX is one table word copied by 16-bit load and store (X doubled, pushed and pulled back); OBJ_VX's high byte is read alone for its sign bit (rol, rol: 8-bit).
; Entry: X object. Exit: as the last call, compare or load left them.
MoveBounceByTable12DE:
.a8
.i8
    lda OBJ_WORK_E,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda MoveBounceByTable12DESpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    CALL VecApplyVelocityX
    lda #$0A
    sta <zProduct1
    lda #$02
    CALL VecProbeTerrain
    txa
    asl a
    tay
    lda OBJ_VX+1,y
    rol a
    rol a
    and #$01
    eor #$01
    asl a
    tay
    lda TileHit,y
    ora TileHit+1,y
    and #$02
    bne @at0
    rts
@at0:
    CALL VecNegateVelocityX
    JUMP VecApplyVelocityX

; @disc bytes List12DE_CD11 71:CD11 9
; @original ListFallThenCrash12DE 71:CCD6
; WHAT IT DOES: Runs the list and $CAF4; carry from it: two sounds, substate on.
; HOW: The calls in turn.
; OBJ_VY -= $0018 is one 16-bit subtract (the routine returns; the original's flags there are the high byte's: Z, N differ and the caller (the object loop) does not read them).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListFallThenCrash12DE:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List12DE_CD11)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL FallToFloor93_12DE
    bcs @at0
    txa
    asl a
    tay
    rep #$20
.a16
    sec
    lda OBJ_VY,y
    sbc #$0018
    sta OBJ_VY,y
    sep #$20
.a8
    rts
@at0:
    lda #$4A
    CALL VecSoundCommand
    lda #$7D
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$01
    sta OBJ_WORK_K,x
    inc OBJ_SUBSTATE,x
    rts

; @disc load scene 5 0 76 78
; @disc bytes StrikeSoundsByStep13FBSounds 70:B7AC 3
; @disc bytes List13FB_B787 70:B787 37
; @original StrikeSoundsByStep13FB 70:B74E
; WHAT IT DOES: Runs the list at $B787, the sound for OBJ_WORK_I at step 10; at its end state 2.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
StrikeSoundsByStep13FB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List13FB_B787)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_ANIM_STEP,x
    cmp #$0A
    bne @at2
    ldy OBJ_WORK_I,x
    dey
    lda StrikeSoundsByStep13FBSounds,y
    CALL VecSoundCommand
@at2:
    lda OBJ_ANIM_STEP,x
    cmp #$0B
    bne @at1
    stz OBJ_WORK_I,x
    lda #$01
    sta OBJ_WORK_L,x
    rts
@at0:
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @disc load stage 14
; @disc bytes ThrowThenWait161CWaits 70:B930 4
; @original ThrowThenWait161C 70:B8F6
; WHAT IT DOES: Animates, throwing kind $36 at frame $21; at the list's end (or off the first screen) state 3 with the next wait.
; HOW: The calls in turn.
; OBJ_Y's high byte alone is tested for zero, so it stays an 8-bit read (slot doubled in Y).
; Entry: X object. Exit: as the last call, compare or load left them.
ThrowThenWait161C:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @at0
    ldy #$02
    CALL FaceAndAnimate161C
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$21
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$36
    JUMP VecStartObjectAtPlace
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    inc OBJ_WORK_F,x
    lda OBJ_WORK_F,x
    and #$03
    tay
    lda ThrowThenWait161CWaits,y
    sta OBJ_WORK_D,x
@at1:
    rts

; @disc ptrs TossThenBecome9B161CLists 70:BABC 4
; @original TossThenBecome9B161C 70:BA83
; WHAT IT DOES: Loads moving away from or toward the player; falls animated for OBJ_WORK_E counts and then becomes kind $9B.
; HOW: The calls in turn.
; The list pointer is one table word copied to zTemp10-11 by 16-bit load and store (A, N, Z differ; the call after sets them).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
TossThenBecome9B161C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CALL VecSideOfPlayer
    and #$01
    beq @at1
    CALL VecNegateVelocityX
@at1:
    rts
@at0:
    dec OBJ_WORK_E,x
    bne @at2
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
@at2:
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
.a16
    lda TossThenBecome9B161CLists,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @disc bytes List161D_C42D 71:C42D 13
; @original FallDroppingKind9C161D 71:C3F4
; WHAT IT DOES: Falls, cleared below the first screen; every eighth count of OBJ_WORK_E leaves a kind $9C object.
; HOW: The calls in turn.
; OBJ_VY += $0014 is one 16-bit add (the call after does not read the flags); OBJ_Y's high byte alone is tested for zero: 8-bit.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
FallDroppingKind9C161D:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List161D_C42D)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    rep #$20
.a16
    clc
    lda OBJ_VY,y
    adc #$0014
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_WORK_E,x
    and #$07
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$9C
    CALL VecStartObjectAtPlace
@at1:
    rts

; @disc load scene 5 0 82 84
; @disc bytes List16CB_B7FD 70:B7FD 49
; @original FallThenGone16CB 70:B7C3
; WHAT IT DOES: Falls animated (sound $8E at step 3); below the first screen the raster effect off and cleared.
; HOW: The calls in turn.
; OBJ_VY += $0009 is one 16-bit add; OBJ_Y's high byte alone is tested for zero (8-bit load sets N, Z).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
FallThenGone16CB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List16CB_B7FD)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bcc @at0
    lda OBJ_ANIM_STEP,x
    cmp #$03
    bne @at0
    lda #$8E
    CALL VecSoundCommand
@at0:
    CALL VecApplyVelocity
    txa
    asl a
    tay
    rep #$20
.a16
    clc
    lda OBJ_VY,y
    adc #$0009
    sta OBJ_VY,y
    sep #$20
.a8
    lda OBJ_Y+1,y
    beq @at1
    stz <zRasterArg
    stz <zRasterEffect
    JUMP VecClearObject
@at1:
    rts

; @original SwingThenScript18DB 70:B53C
; WHAT IT DOES: Bobs by the cosine of OBJ_WORK_G; after OBJ_WORK_E counts script $83, substate on.
; HOW: The calls in turn.
; The scale ($00E0 in zTemp00-01) and the product word zProduct1-2 copied to OBJ_VY are 16-bit; A, N, Z differ and are set again by the next load or call.
; Entry: X object. Exit: as the last call, compare or load left them.
SwingThenScript18DB:
.a8
.i8
    rep #$20
.a16
    lda #$00E0
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_G,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
.a16
    lda <zProduct1
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocityY
    lda OBJ_WORK_G,x
    clc
    adc #$04
    sta OBJ_WORK_G,x
    dec OBJ_WORK_E,x
    bne @at0
    phx
    lda #$83
    ldx #$04
    CALL VecStartScriptSlotKind1
    plx
    lda #$80
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SwingThenChannel18DB 70:B575
; WHAT IT DOES: Bobs by the cosine of OBJ_WORK_G; after OBJ_WORK_E counts list channel $82, state on.
; HOW: The calls in turn.
; The scale ($00E0 in zTemp00-01) and the product word zProduct1-2 copied to OBJ_VY are 16-bit; A, N, Z differ and are set again by the next load or call.
; Entry: X object. Exit: as the last call, compare or load left them.
SwingThenChannel18DB:
.a8
.i8
    rep #$20
.a16
    lda #$00E0
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_G,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
.a16
    lda <zProduct1
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocityY
    lda OBJ_WORK_G,x
    clc
    adc #$04
    sta OBJ_WORK_G,x
    dec OBJ_WORK_E,x
    bne @at0
    phx
    lda #$82
    ldx #$05
    CALL VecStartListChannelKind2
    plx
    stz OBJ_FRAME,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @disc load stage 16
; @disc bytes WalkInsideScreen18DCSpeeds 70:B6FA 4
; @disc bytes List18DC_B6E9 70:B6E9 9
; @original WalkInsideScreen18DC 70:B900
; WHAT IT DOES: Between X $40 and $C0 on the first screen walks; outside it the substate counts on.
; HOW: The calls in turn.
; OBJ_X is tested by its halves (high byte zero, low byte in $40-$BF): 8-bit reads; OBJ_VX is one table word copied by 16-bit load and store (X doubled, pushed and pulled back).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
WalkInsideScreen18DC:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne @at0
    lda OBJ_X,y
    cmp #$C0
    bcs @at0
    cmp #$40
    bcc @at0
    rep #$20
.a16
    lda #.loword(List18DC_B6E9)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda WalkInsideScreen18DCSpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    JUMP VecApplyVelocityX
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts

; @original MarkInPool18DD 71:C173
; WHAT IT DOES: Marks (bit 7) one unmarked entry of the 112 at $3F90; with none left script $85, a wait and the state on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
MarkInPool18DD:
.a8
.i8
    lda #$10
    sta <zTemp00
@at0:
    CALL VecNextRandom
    and #$7F
    cmp #$70
    bcs @at0
    tay
    lda ObjectPool3F90,y
    bpl @at1
    dec <zTemp00
    bne @at0
    ldy #$00
@at2:
    lda ObjectPool3F90,y
    bpl @at1
    iny
    cpy #$70
    bne @at2
    phx
    ldx #$0B
    lda #$85
    CALL VecStartScriptSlotKind1
    plx
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
    rts
@at1:
    ora #$80
    sta ObjectPool3F90,y
    rts

