; calls_b17.s: asm/rondo/object/calls_b17.s converted for the SA-1 (snes/game/CONVENTIONS.md): 17 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export LoadSpeedThenFall088C, ListThenScatter0E0C, BounceOnFloor0E0C, TumbleThenGone0EBB
.export ChooseNextAct0F6C, StartMarkerLeft101F, WakeOnRoute101F, ChargeList117F
.export FaceIfThenAttack12DC, OrbitByTrail12DD, StrikeList12DE, BoxByPreviousFrame161E
.export PushWithin161E, RiseListSlowing16CC, SpitByStep18DB, TakeFromPool18DD
.export ChooseNextAct0F6CDone

.segment "CODE"
.a8
.i8

; @disc load scene 5 0 31 33
; @disc bytes LoadSpeedThenFall088CSpeeds 70:B8A8 64
; @disc bytes List088C_B8E8 70:B8E8 15
; @original LoadSpeedThenFall088C 70:B870
; WHAT IT DOES: First loads with the speeds OBJ_WORK_D picks; then animates, falling without limit.
; HOW: The calls in turn. 16-bit: the speeds table entry (4 bytes) is two words into OBJ_VX and OBJ_VY (the slot doubled in X, X pushed and pulled) and the list pointer is one word store. Flags at exit: dead (the object loop ignores them).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadSpeedThenFall088C:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_WORK_D,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadSpeedThenFall088CSpeeds,y
    sta OBJ_VX,x
    lda LoadSpeedThenFall088CSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(List088C_B8E8)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @disc load scene 5 0 55 57
; @disc bytes List0E0C_BD2F 70:BD2F 63
; @original ListThenScatter0E0C 70:BCFA
; WHAT IT DOES: At the end of the list at $BD2F starts the pieces, sound $25, and goes on, still and not hit-tested.
; HOW: The calls in turn. 16-bit: the list pointer (one word store) and OBJ_VY cleared by one word store (the slot doubled in X, X pushed and pulled). Flags at exit: dead (the object loop ignores them).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenScatter0E0C:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List0E0C_BD2F)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    CALL StartSevenKind26_0E0C
    lda #$25
    CALL VecSoundCommand
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_SPRITE_ATTR,x
    ora #$10
    sta OBJ_SPRITE_ATTR,x
    lda #$60
    sta OBJ_WORK_E,x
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
    inc OBJ_STATE,x
@at0:
    rts

; @disc bytes BounceOnFloor0E0CBounces 70:BEE6 6
; @original BounceOnFloor0E0C 70:BE89
; WHAT IT DOES: Every other frame falls; on the floor at Y $B9 bounces three times, then the state goes on.
; HOW: The calls in turn. OBJ_Y is read and written by its low byte only (the original compares it with an 8-bit height, no carry into the high byte: byte data, the slot doubled in Y); the bounce table entry is one word store into OBJ_VY (the slot doubled in X, X pushed and pulled, 16-bit). Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
BounceOnFloor0E0C:
    .a8
    .i8
    CALL SpawnWithSoundAtRandom0E0C
    lda <zWaveCounter
    and #$01
    bne @at0
    CALL VecApplyGravity
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y,y                 ; the position's low byte alone, against an 8-bit height
    cmp #$B9
    bcc @at0
    lda #$B9
    sta OBJ_Y,y
    lda OBJ_WORK_D,x
    cmp #$03
    bcs @at1
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda BounceOnFloor0E0CBounces,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_WORK_D,x
@at0:
    rts
@at1:
    inc OBJ_STATE,x
    rts

; @original TumbleThenGone0EBB 70:B74C
; WHAT IT DOES: First knocked up with its X speed halved; then $A92E each count until OBJ_WORK_L runs out, and cleared.
; HOW: The calls in turn. 16-bit: OBJ_VY plus $0300 and OBJ_VX arithmetic shifted right (cmp #$8000 / ror), the slot doubled in Y. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
TumbleThenGone0EBB:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL StartThrownItem
    stz OBJ_HITBOX_ON,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0300
    sta OBJ_VY,y
    lda OBJ_VX,y
    cmp #$8000
    ror a
    sta OBJ_VX,y
    sep #$20
    .a8
    lda #$18
    sta OBJ_WORK_L,x
    rts
@at0:
    dec OBJ_WORK_L,x
    bne @at1
    JUMP VecClearObject
@at1:
    JUMP StartThrownItem

; @disc load scene 5 0 61 63
; @disc bytes ChooseNextAct0F6CSteps 70:BD60 32
; @original ChooseNextAct0F6C 70:BD3E
; WHAT IT DOES: Runs the overlay's checks and list; at the list's end goes to $BC84; on marked animation steps runs $C377.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ChooseNextAct0F6C:
    .a8
    .i8
    CALL StartLeapWhenHurtAnswerYes
    bcc @at0
    rts
@at0:
    CALL HurtOnceThenAnswerYes
    bcc @at1
    rts
@at1:
    CALL StepListByNumberTableC585
    beq @at2
    bcc @at3
    ldy OBJ_ANIM_STEP,x
    lda ChooseNextAct0F6CSteps,y
    beq @at3
    CALL ToggleFacing
@at3:
    rts
@at2:
    jmp ChooseNextAct0F6CDone

; @original ChooseNextAct0F6CDone 70:BC84
; WHAT IT DOES: State 3, OBJ_FALL_DRIFT_DELAY 0, the routine at $C35F, X speed $FF60 turned round when facing left (the code at 70:BC84, which the disassembly has no routine for).
; HOW: Decoded from the disc image: the instructions of the original, one for one. 16-bit: the X speed $FF60 is one word store into OBJ_VX (the slot doubled in Y). The flags at exit are those of the facing test or of the call it jumps to.
; Entry: X object. Exit: as the last instruction left them.
ChooseNextAct0F6CDone:
    .a8
    .i8
    lda #$03
    sta OBJ_STATE,x
    lda #$00
    sta OBJ_FALL_DRIFT_DELAY,x
    CALL ClearAnimationThenStepListC585
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FF60
    sta OBJ_VX,y
    sep #$20
    .a8
    lda OBJ_FACING_LEFT,x
    beq @at0
    JUMP VecNegateVelocityX
@at0:
    rts

; @original StartMarkerLeft101F 71:D007
; WHAT IT DOES: Entered with Z clear: starts kind $BB two slots below, $50 to the left.
; HOW: The calls in turn. 16-bit: the new slot (Y)'s OBJ_X minus $50 as one word subtract (the slot doubled in X, X pushed and pulled; Y kept). Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
StartMarkerLeft101F:
    .a8
    .i8
    beq @at0
    txa
    dec a
    dec a
    tay
    CALL VecClearObjectInY
    lda #$BB
    CALL VecStartObjectAtPlace
    phx
    tya
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X,x
    sec
    sbc #$0050
    sta OBJ_X,x
    sep #$20
    .a8
    plx
@at0:
    rts

; @original WakeOnRoute101F 71:D166
; WHAT IT DOES: State 1 waits for the route to be set: then list channel $83, script $87; the wave's phase is cleared otherwise and after.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
WakeOnRoute101F:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    dec a
    bne @at1
    lda <zField8C
    beq @at2
    lda CameraWavePhase
    bne @at2
    lda OBJ_KIND,x
    ora #$80
    sta OBJ_KIND,x
    inc OBJ_STATE,x
    lda #$83
    phx
    ldx #$06
    CALL VecStartListChannelKind2
    lda #$87
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
@at1:
    stz CameraWavePhase
@at2:
    rts

; @disc load stage 11
; @disc bytes ChargeList117FSpeeds 71:D5BB 2
; @disc bytes List117F_D5BD 71:D5BD 67
; @original ChargeList117F 71:D584
; WHAT IT DOES: Runs the list at $D5BD; on each new frame moves at the facing's speed (sounds at step 9); at its end substate 2.
; HOW: The calls in turn. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ChargeList117F:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List117F_D5BD)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_ANIM_STEP,x
    cmp #$09
    bne @at2
    lda #$E0
    CALL VecSoundCommand
    lda #$07
    CALL VecSoundCommand
@at2:
    ldy OBJ_FACING_LEFT,x
    lda ChargeList117FSpeeds,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y              ; the speed is the high byte alone (byte data)
    JUMP ProbeHeightCall117F_46F
@at0:
    lda #$40
    sta OBJ_WORK_D,x
    lda #$02
    sta OBJ_SUBSTATE,x
@at1:
    rts

; @original FaceIfThenAttack12DC 70:BD0A
; WHAT IT DOES: Entered with Z set faces the player first; runs $BCDB; with carry clear and the player at least $70 across, state 2; the rest is FaceByBitThenNear12DC's code.
; HOW: The calls in turn.
; The original runs on into FaceByBitThenNear12DC from here: its instructions follow (labels @tail, @off).
; Entry: X object. Exit: as the last call, compare or load left them.
FaceIfThenAttack12DC:
    .a8
    .i8
    bne @off5
    CALL VecSideOfPlayer
@tail:
    and #$01
    sta OBJ_FACING_LEFT,x
@off5:
    CALL CountToState4_12DC
    bcs @t0
    CALL VecDistanceXToPlayer
    cmp #$70
    bcc @t0
    lda #$02
    sta OBJ_STATE,x
@t0:
    rts

; @disc load stage 12
; @disc bytes OrbitByTrail12DDLags 71:C0A9 10
; @original OrbitByTrail12DD 71:C073
; WHAT IT DOES: Runs $C0B3, then out at the angle the trail holds at this piece's lag, runs $C0FF; slot $10's OBJ_WORK_M counts the state on.
; HOW: The calls in turn. 16-bit: the speed word zTemp00-01 (low byte 0, high byte OBJ_WORK_I) is one word store. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
OrbitByTrail12DD:
    .a8
    .i8
    CALL FollowSlot16Piece12DD_0B3
    ldy OBJ_WORK_D,x
    lda OrbitByTrail12DDLags,y
    tay
    rep #$20
    .a16
    lda OBJ_WORK_I,x
    and #$00FF
    xba
    sta <zTemp00                ; the speed word: low byte 0, high byte OBJ_WORK_I
    sep #$20
    .a8
    lda OverlayRamBA41,y
    sta OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda #$08
    sta <zTemp00
    lda #$FF
    sta <zTemp01
    CALL AddWhileNotAt12DD
    lda OBJ_WORK_M+16
    beq @at0
    lda #$18
    sta OBJ_WORK_H,x
    inc OBJ_STATE,x
@at0:
    rts

; @disc bytes List12DE_CC8F 71:CC8F 29
; @original StrikeList12DE 71:CC58
; WHAT IT DOES: Runs the list at $CC8F, sound $1A at step 4; at its end, or at frame $75 with slot $11 free to, state 3.
; HOW: The calls in turn. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
StrikeList12DE:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List12DE_CC8F)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_ANIM_STEP,x
    cmp #$04
    bne @at2
    lda #$1A
    CALL VecSoundCommand
    rts
@at2:
    lda OBJ_FRAME,x
    cmp #$75
    bne @at1
    lda OBJ_WORK_D+17
    bne @at1
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @disc load stage 14
; @disc bytes BoxByPreviousFrame161EBoxes 71:C8B5 112
; @original BoxByPreviousFrame161E 71:C87F
; WHAT IT DOES: Takes the previous slot's place and facing, and its hit box by that slot's frame (from $57).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
BoxByPreviousFrame161E:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    lda OBJ_FACING_LEFT-1,x
    sta OBJ_FACING_LEFT,x
    lda OBJ_FRAME-1,x
    sec
    sbc #$57
    asl a
    asl a
    tay
    lda BoxByPreviousFrame161EBoxes,y
    sta OBJ_HITBOX_DX,x
    lda BoxByPreviousFrame161EBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda BoxByPreviousFrame161EBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda BoxByPreviousFrame161EBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @disc bytes PushWithin161EPushes 71:CEEA 2
; @disc bytes PushWithin161EHeights 71:CEEC 20
; @original PushWithin161E 71:CEB8
; WHAT IT DOES: Within $14 across and touching: pushes the player along, X by the start argument, Y by the object's speed.
; HOW: The calls in turn. 16-bit: OBJ_VY copied to zPushYLo-zPushYHi as one word (the slot doubled in Y). Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
PushWithin161E:
    .a8
    .i8
    CALL VecDistanceXToPlayer
    cmp #$14
    bcs @at0
    tay
    lda PushWithin161EHeights,y
    clc
    adc #$12
    sta <zTemp09
    lda #$17
    sta <zTemp08
    CALL ContactWithPlayer
    bcc @at0
    lda <zPlayerPush
    ora #$30
    sta <zPlayerPush
    ldy OBJ_START_ARG,x
    lda PushWithin161EPushes,y
    sta <zPushXHi
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sta <zPushYLo
    sep #$20
    .a8
@at0:
    rts

; @disc load scene 5 0 82 84
; @disc bytes List16CC_B901 70:B901 17
; @original RiseListSlowing16CC 70:B8CA
; WHAT IT DOES: Moves along Y taking $10 off the speed; when it turns negative: sound $8F, a wait of $40, state on.
; HOW: The calls in turn. 16-bit: the list pointer and OBJ_VY less $0010 (one word subtract, its carry tested, the slot doubled in Y); the position's high byte alone is tested as a byte. Flags at exit: dead (the object loop ignores them).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
RiseListSlowing16CC:
    .a8
    .i8
    CALL PlaceChain16CC
    rep #$20
    .a16
    lda #.loword(List16CC_B901)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    lda OBJ_Y+1,y               ; the position's high byte alone (byte data)
    bne @at0
    rep #$20
    .a16
    lda OBJ_VY,y
    sec
    sbc #$0010
    sta OBJ_VY,y
    sep #$20
    .a8
    bcs @at0                    ; the word subtract's carry, as the original's chain
    lda #$8F
    CALL VecSoundCommand
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SpitByStep18DB 70:B3B1
; WHAT IT DOES: At animation step 7 starts kind $27 in slot $33; at step 8 sound $26 and kind $28 in slots $30-$32.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SpitByStep18DB:
    .a8
    .i8
    lda OBJ_ANIM_STEP,x
    cmp #$07
    beq @at0
    cmp #$08
    bne @at1
    lda #$26
    CALL VecSoundCommand
    ldy #$30
@at2:
    CALL VecClearObjectInY
    lda #$28
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    iny
    cpy #$33
    bcc @at2
@at1:
    rts
@at0:
    ldy #$33
    CALL VecClearObjectInY
    lda #$27
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    rts

; @original TakeFromPool18DD 71:C1AD
; WHAT IT DOES: Takes one marked entry (bit 7) of the 112 at $3F90, 16 random tries and then a search; with none left a count of $40 in OBJ_WORK_E, the raster effect off, state on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
TakeFromPool18DD:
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
    bmi @at1
    dec <zTemp00
    bne @at0
    ldy #$00
@at2:
    lda ObjectPool3F90,y
    bmi @at1
    iny
    cpy #$70
    bne @at2
    lda #$40
    sta OBJ_WORK_E,x
    stz <zRasterEffect
    inc OBJ_STATE,x
    rts
@at1:
    CLA_KEEP
    sta ObjectPool3F90,y
    rts

