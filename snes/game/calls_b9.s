; Converted from asm/rondo/object/calls_b9.s for the SA-1 (every routine of the file). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head. Word fields of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollX...) are one word for the
; original's low and high byte arrays: the routines that carry between the two bytes work on the word (16-bit, the slot doubled in X or Y); WX reaches one byte of a word (byte data).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export CountThenErupt09EB, FallThenBecome2E_0CAC, CircleFromCentre0CAD, DebrisBelow0EBB
.export WalkListThenState0EBD, SpeedRowByWorkI0EBF, SpeedByDistance0F6C, ScatterEightThenClearPair101B
.export ArenaLimits101C, FlyOffWhenSourceGone101C, ShootAtFrameAB_101D, LandThenWake101E
.export SpiralThenSound10CD, RiseToLine117B, LeapByDistance117D, LoadOrAimFromPrevious117F
.export WaitForScreen3_12DB, ParryWhenHit12DC, SpawnThreeAtStep12DC, FollowSlot16Piece12DD_0B3
.export FollowSlot16Piece12DD_14D, ListThenHitTest13FC, RiseWithRoute161F, ListSpawnWhileCount16CC
.export DiveThenSound18DB

.segment "CODE"
.a8
.i8

; A word field of the slot in X (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, the scroll words): the instruction on the byte `off`
; of its element, X doubled for it and put back; A, Y and every flag as the instruction leaves them.
.macro WX op, arr, off
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
    op arr+off,x
    XKEEP
.endmacro


; @original CountThenErupt09EB 70:B280
; WHAT IT DOES: Counts OBJ_WORK_D; then a kind $2E object in slot $11, sound $A2, rising unseen with the raster effect
; (secret stage 05's overlay).
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back). 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenErupt09EB:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    ldy #$11
    CALL VecClearObjectInY
    lda #$2E
    CALL VecStartObjectAtPlace
    lda #$A2
    CALL VecSoundCommand
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FF80
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    stz OBJ_FRAME,x
    lda #$0B
    sta <zRasterEffect
    lda #$C0
    sta <zRasterArg
    inc OBJ_STATE,x
@at0:
    rts

; @original FallThenBecome2E_0CAC 70:B9E1
; WHAT IT DOES: Falls playing the list at $BA0D; five screens down becomes kind $2E and clears slot $11 (secret stage
; 07's overlay).
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back). 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
FallThenBecome2E_0CAC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(FallThenBecome2E_0CACListBA0D)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL SpawnWithSound0CAC
    CALL VecApplyGravity
    CALL VecApplyVelocityY
    WX lda, OBJ_Y, 1
    cmp #$05
    bcc @at0
    CALL VecClearObject
    lda #$2E
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    ldy #$11
    CALL VecClearObjectInY
@at0:
    rts

; @original CircleFromCentre0CAD 71:C03A
; WHAT IT DOES: Spirals in from the screen's centre: a place at angle OBJ_WORK_E, radius OBJ_WORK_G, until the radius
; is gone.
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back). 16-bit: OBJ_X, OBJ_Y, zTemp00 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
CircleFromCentre0CAD:
.a8
.i8
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$0080
    sta OBJ_X,x
    lda #$0070
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    lda OBJ_WORK_G,x
    xba
    lda #$00
    rep #$20
.a16
    sta <zTemp00                ; the speed word: OBJ_WORK_G over 0
    sep #$20
.a8
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    inc OBJ_WORK_E,x
    dec OBJ_WORK_G,x
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original DebrisBelow0EBB 70:B490
; WHAT IT DOES: Sound $23 and the debris at $A90B eight dots below, then stops at Y $9A (Stage 09's overlay).
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back). 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
DebrisBelow0EBB:
.a8
.i8
    lda #$9A
    WX sta, OBJ_Y, 0
    WX lda, OBJ_Y, 0
    pha
    clc
    adc #$08
    WX sta, OBJ_Y, 0
    lda #$23
    CALL VecSoundCommand
    CLA_KEEP
    CALL StartDebrisBurst
    pla
    WX sta, OBJ_Y, 0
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
    stz OBJ_SUBSTATE,x
    stz OBJ_WORK_K,x
    rts

; @original WalkListThenState0EBD 71:C502
; WHAT IT DOES: Walks playing the list at $C52D; OBJ_WORK_G 1 means state 3, bit 7 a random state step (Stage 09's
; overlay).
; HOW: The calls in turn. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
WalkListThenState0EBD:
.a8
.i8
    CALL VecApplyVelocityX
    rep #$20
.a16
    lda #.loword(WalkListThenState0EBDListC52D)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_G,x
    cmp #$01
    beq @at0
    lda OBJ_WORK_G,x
    bpl @at1
    CALL VecNextRandom
    and #$7F
    bne @at1
    inc OBJ_STATE,x
    rts
@at0:
    lda #$03
    sta OBJ_STATE,x
@at1:
    rts

; @original SpeedRowByWorkI0EBF 71:D25D
; WHAT IT DOES: The speeds of row OBJ_WORK_I, OBJ_WORK_E counted, X reversed toward the player (Stage 09's overlay).
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back). 16-bit: SpeedRowByWorkI0EBFSpeeds, OBJ_VX, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
SpeedRowByWorkI0EBF:
.a8
.i8
    lda OBJ_WORK_I,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda SpeedRowByWorkI0EBFSpeeds,y
    sta OBJ_VX,x
    lda SpeedRowByWorkI0EBFSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    inc OBJ_WORK_E,x
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    JUMP VecNegateVelocityX
@at0:
    rts

; @original SpeedByDistance0F6C 70:BF97
; WHAT IT DOES: An X speed by how far the player is (four bands), reversed when facing left (secret stage 09's
; overlay).
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back). 16-bit: SpeedByDistance0F6CSpeeds, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
SpeedByDistance0F6C:
.a8
.i8
    CALL VecDistanceXToPlayer
    ldy #$00
    cmp #$48
    bcc @at0
    iny
    iny
    cmp #$58
    bcc @at0
    iny
    iny
    cmp #$68
    bcc @at0
    iny
    iny
@at0:
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda SpeedByDistance0F6CSpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    lda OBJ_FACING_LEFT,x
    bne @at1
    rts
@at1:
    JUMP VecNegateVelocityX

; @original ScatterEightThenClearPair101B 70:B17B
; WHAT IT DOES: Starts eight numbered kind $25 objects, then clears this slot and the next (Stage 0A's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ScatterEightThenClearPair101B:
.a8
.i8
    stz <zTemp00
@at1:
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$25
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda #$17
    sta OBJ_WORK_E,y
    lda <zTemp00
    sta OBJ_START_ARG,y
    inc <zTemp00
    lda <zTemp00
    cmp #$08
    bcc @at1
@at0:
    CALL VecClearObject
    inx
    CALL VecClearObject
    dex
    rts

; @original ArenaLimits101C 70:BE20
; WHAT IT DOES: Holds the scroll at screen 6 until slots $18, $1A and $1C are empty, then frees it to screen 8 (Stage
; 0A's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ArenaLimits101C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda ScrollXHiScreen
    cmp #$06
    bne @at1
    lda #$06
    sta ScrollXMinHi
    inc OBJ_STATE,x
@at1:
    rts
@at0:
    lda OBJ_KIND+24
    ora OBJ_KIND+26
    ora OBJ_KIND+28
    bne @at1
    lda #$08
    sta ScrollXMaxHi
    CALL VecRecordObjectEvent
    JUMP VecClearObject

; @original FlyOffWhenSourceGone101C 70:BEC0
; WHAT IT DOES: Once the slot the start argument names is empty, flies off up and back with frame $81 (Stage 0A's
; overlay).
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back). 16-bit: OBJ_VY, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
FlyOffWhenSourceGone101C:
.a8
.i8
    ldy OBJ_START_ARG,x
    lda OBJ_KIND,y
    bne @at0
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FE00
    sta OBJ_VY,x
    lda #$FF00
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    lda OBJ_FACING_LEFT,x
    beq @at1
    CALL VecNegateVelocityX
@at1:
    lda #$81
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ShootAtFrameAB_101D 71:C2DF
; WHAT IT DOES: Plays the list at $C30A; at frame $AB sound $27 and a kind $BA object in the next slot (Stage 0A's
; overlay).
; HOW: The calls in turn. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
ShootAtFrameAB_101D:
.a8
.i8
    rep #$20
.a16
    lda #.loword(ShootAtFrameAB_101DListC30A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bcc @at0
    lda OBJ_FRAME,x
    cmp #$AB
    bne @at0
    lda #$27
    CALL VecSoundCommand
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$BA
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
@at0:
    rts

; @original LandThenWake101E 71:C8F0
; WHAT IT DOES: Falls playing the list at $C91B; once hit or the player within $70 dots, hit-tested and the state on
; (Stage 0A's overlay).
; HOW: The calls in turn. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
LandThenWake101E:
.a8
.i8
    rep #$20
.a16
    lda #.loword(LandThenWake101EListC91B)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda #$08
    CALL VecStopOnLanding
    lda OBJ_HIT_TAKEN,x
    bne @at0
    CALL VecDistanceXToPlayer
    cmp #$70
    bcs @at1
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at1:
    rts

; @original SpiralThenSound10CD 71:C09A
; WHAT IT DOES: Moves at angle OBJ_WORK_D while OBJ_WORK_G counts; then sound $1D on screen, else cleared (secret
; stage 0A's overlay).
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back). 16-bit: zTemp00, OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
SpiralThenSound10CD:
.a8
.i8
    lda OBJ_WORK_E,x
    xba
    lda OBJ_WORK_F,x
    rep #$20
.a16
    sta <zTemp00                ; the speed word: OBJ_WORK_E over OBJ_WORK_F
    sep #$20
.a8
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    dec OBJ_WORK_G,x
    bne @at0
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    ora OBJ_Y,y
    and #$FF00                  ; the high bytes of both, ORed
    sep #$20
.a8
    beq @at1
    JUMP VecClearObject
@at1:
    lda #$1D
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original RiseToLine117B 70:B1D4
; WHAT IT DOES: While below the line OBJ_WORK_E, rises with growing speed; at the line it stops there (Stage 0B's
; overlay).
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back). 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
RiseToLine117B:
.a8
.i8
    WX lda, OBJ_Y, 0
    cmp OBJ_WORK_E,x
    bcc @at0
    beq @at0
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    sec
    sbc #$0030
    sta OBJ_VY,y
    sep #$20
.a8
    rts
@at0:
    lda OBJ_WORK_E,x
    WX sta, OBJ_Y, 0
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
    rts

; @original LeapByDistance117D 71:C102
; WHAT IT DOES: A leap whose X speed is by the player's distance, reversed when OBJ_WORK_E (Stage 0B's overlay).
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back). 16-bit: LeapByDistance117DSpeeds, OBJ_VX, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
LeapByDistance117D:
.a8
.i8
    inc OBJ_SUBSTATE,x
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda LeapByDistance117DSpeeds,y
    sta OBJ_VX,x
    lda #$FB80
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda OBJ_WORK_E,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original LoadOrAimFromPrevious117F 71:D23E
; WHAT IT DOES: In state 0 loads the record; later keeps the previous slot's place and attribute and shows the frame
; aiming at the player.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadOrAimFromPrevious117F:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_SPRITE_ATTR-1,x
    sta OBJ_SPRITE_ATTR,x
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    CALL VecAngleToPlayer
    clc
    adc #$10
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc #$75
    sta OBJ_FRAME,x
    rts

; @original WaitForScreen3_12DB 70:B13C
; WHAT IT DOES: Holds the player's pad bytes while playing the list at $B168 until screen 3; then records the event,
; state on (Stage 0C's overlay).
; HOW: The calls in turn. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
WaitForScreen3_12DB:
.a8
.i8
    lda #$03
    sta OBJ_WORK_E
    lda #$02
    sta PlayerStartPose
    stz OBJ_WORK_F
    rep #$20
.a16
    lda #.loword(WaitForScreen3_12DBListB168)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda ScrollXHiScreen
    cmp #$03
    bcc @at0
    CALL VecRecordObjectEvent
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @original ParryWhenHit12DC 70:BB31
; WHAT IT DOES: In states 2 and 3 a hit of 5 or more: sound $78, turn to the player, state 5 (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ParryWhenHit12DC:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    lda OBJ_STATE,x
    cmp #$02
    beq @at1
    cmp #$03
    bne @at0
@at1:
    lda #$78
    CALL VecSoundCommand
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
@at0:
    rts

; @original SpawnThreeAtStep12DC 70:BE03
; WHAT IT DOES: At animation step 10: sound $25 and three numbered kind $30 objects with the facing (Stage 0C's
; overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnThreeAtStep12DC:
.a8
.i8
    lda OBJ_ANIM_STEP,x
    cmp #$0A
    bne @at0
    lda #$25
    CALL VecSoundCommand
    stz <zTemp00
@at1:
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$30
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_START_ARG,y
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    inc <zTemp00
    lda <zTemp00
    cmp #$03
    bcc @at1
@at0:
    rts

; @original FollowSlot16Piece12DD_0B3 71:C0B3
; WHAT IT DOES: Follows the previous slot at an offset from a table by OBJ_WORK_D and slot $10's facing, with its
; attribute and hit-test.
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back).
; Entry: X object. Exit: as the last call, compare or load left them.
FollowSlot16Piece12DD_0B3:
.a8
.i8
    lda OBJ_SPRITE_ATTR+16
    sta OBJ_SPRITE_ATTR,x
    lda OBJ_HITBOX_ON+16
    sta OBJ_HITBOX_ON,x
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    lda OBJ_WORK_D,x
    asl a
    asl a
    clc
    adc OBJ_FACING_LEFT+16
    tay
    lda FollowSlot16Piece12DD_0B3Offsets,y
    WX sta, OBJ_VX, 1
    lda FollowSlot16Piece12DD_0B3Offsets+2,y
    WX sta, OBJ_VY, 1
    CALL VecApplyVelocity
    rts

; @original FollowSlot16Piece12DD_14D 71:C14D
; WHAT IT DOES: Follows the previous slot at an offset from a table by OBJ_WORK_D and slot $10's facing, with its
; attribute and hit-test.
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back).
; Entry: X object. Exit: as the last call, compare or load left them.
FollowSlot16Piece12DD_14D:
.a8
.i8
    lda OBJ_SPRITE_ATTR+16
    sta OBJ_SPRITE_ATTR,x
    lda OBJ_HITBOX_ON+16
    sta OBJ_HITBOX_ON,x
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    lda OBJ_WORK_D,x
    asl a
    asl a
    clc
    adc OBJ_FACING_LEFT+16
    tay
    lda FollowSlot16Piece12DD_14DOffsets,y
    WX sta, OBJ_VX, 1
    lda FollowSlot16Piece12DD_14DOffsets+2,y
    WX sta, OBJ_VY, 1
    CALL VecApplyVelocity
    rts

; @original ListThenHitTest13FC 70:BC22
; WHAT IT DOES: Plays the list at $BC4D; then hit-tested with fresh work bytes, substate on (secret stage 0C's
; overlay).
; HOW: The calls in turn. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenHitTest13FC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(ListThenHitTest13FCListBC4D)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda #$12
    sta OBJ_WORK_C,x
    stz OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    lda #$01
    sta OBJ_WORK_H,x
    lda #$00
    sta OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original RiseWithRoute161F 71:D269
; WHAT IT DOES: Loads; once zField8C is set rises two dots a frame until Y low passes $80 and is cleared (Stage 0E's
; overlay).
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back).
; Entry: X object. Exit: as the last call, compare or load left them.
RiseWithRoute161F:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$44
    sta OBJ_FRAME,x
@at2:
    rts
@at0:
    dec a
    bne @at1
    lda <zField8C
    beq @at2
    inc OBJ_STATE,x
    rts
@at1:
    WX dec, OBJ_Y, 0
    WX dec, OBJ_Y, 0
    bpl @at2
    JUMP VecClearObject

; @original ListSpawnWhileCount16CC 70:BA04
; WHAT IT DOES: Plays the list at $B9EA starting a kind $26 object every eighth count of OBJ_WORK_D; then stops,
; substate on (secret stage 0E's overlay).
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back). 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: zTemp10, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
ListSpawnWhileCount16CC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(ListSpawnWhileCount16CCListB9EA)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_D,x
    and #$07
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$26
    CALL VecStartObjectAtPlace
@at0:
    dec OBJ_WORK_D,x
    bne @at1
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
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original DiveThenSound18DB 70:B510
; WHAT IT DOES: Rises slowing under gravity $18; at the top sound $93, slot $40 to state 2, substate on (Stage 10's
; overlay).
; HOW: The calls in turn. Word fields of the slot by WX/WY (the slot doubled, put back). 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
DiveThenSound18DB:
.a8
.i8
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$0018
    sta OBJ_VY,y
    sep #$20
.a8
    bmi @at0
    lda #$93
    CALL VecSoundCommand
    lda #$02
    sta OBJ_STATE+64
    lda #$80
    sta OBJ_WORK_E,x
    stz OBJ_WORK_G,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc load scene 51
; @disc bytes FallThenBecome2E_0CACListBA0D 70:BA0D 18
; @disc load scene 60
; @disc bytes WalkListThenState0EBDListC52D 71:C52D 10
; @disc bytes SpeedRowByWorkI0EBFSpeeds 71:D289 8
; @disc load scene 63
; @disc bytes SpeedByDistance0F6CSpeeds 70:BFC2 16
; @disc load scene 66
; @disc bytes ShootAtFrameAB_101DListC30A 71:C30A 114
; @disc bytes LandThenWake101EListC91B 71:C91B 10
; @disc load scene 72
; @disc bytes LeapByDistance117DSpeeds 71:C12E 64
; @disc load scene 75
; @disc bytes WaitForScreen3_12DBListB168 70:B168 6
; @disc bytes FollowSlot16Piece12DD_0B3Offsets 71:C0DF 8
; @disc bytes FollowSlot16Piece12DD_14DOffsets 71:C179 8
; @disc load scene 78
; @disc bytes ListThenHitTest13FCListBC4D 70:BC4D 28
; @disc load scene 84
; @disc bytes ListSpawnWhileCount16CCListB9EA 70:B9EA 18
