; asm/rondo/object/calls_b6.s converted for the SA-1: object routines of the stage overlays (see each routine's header).
; Conventions: snes/game/CONVENTIONS.md; macros: huc.inc, slot.inc, batch1.inc and the word-field macros below.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export FallThenBecome22_072C_at0
.export ClearPairAndStop05CB, FallThenBecome22_072C, ToState11WhenHit088A, SpawnWithRandom0B4C, Frame44AndChannel0E0B, SpawnScattered0EBB
.export FallAndDropEmbers0EBD, ListFaceThenNear0EBE, PlaceAtRandom0EBF, LoadAndStart24_101B, SpawnAtStep101C, SpawnInTurn101E
.export LoadOrFallList10CC, NextRandomMove117D, ListSpeedThenCount117F, RunThenFall12DA, CountScriptAndChannel12DB, LoadRiseAndScript12DB
.export ListThenWideBox12DB, ListThenShoot12DD, MoveSoundThenWait12DE, CountThenSpeed12DE, LoadWithCompanions12DE, SoundAndNextOfCycle12DE
.export ListThenLeap12DE, LandAtA8_13FB, CycleAndSpawn13FB, ListThenRaster13FC, DissolveSinkThenBecome43_13FC, FollowSlot16UntilLow13FC
.export LoadTurnAndRise13FC, ListRiseUntil13FC_275, ListRiseUntil13FD_15F, AimWhenBothReady13FD, AccelerateUp18DB, SpawnInRow64_18DB
.export SoundAndClearThree18DC, LoadSpeedByFacingAndSlot18DC

.segment "CODE"
.a8
.i8

; The slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY: two bytes a slot) are 16-bit in the routines that add, subtract, copy or clear a
; word (the slot doubled in X or Y, put back from the stack). The macros below reach ONE byte of such a word (byte data: a high byte
; stored on its own, a low byte compared with a constant): `WLDA OBJ_VY,1` is the original's OBJ_VY_HI,x. Y, X, A (except as the one
; instruction changes it) and every flag are as the original's one instruction leaves them (slot.inc's YKEEP, batch1.inc's SLOT_Y2).
.macro WLDA f_, h_
    phy
    SLOT_Y2
    lda f_+h_,y
    YKEEP
.endmacro
.macro WSTA f_, h_
    phy
    SLOT_Y2
    sta f_+h_,y
    YKEEP
.endmacro
.macro WSTZ f_, h_
    phy
    php
    pha
    txa
    asl a
    tay
    lda #$00
    sta f_+h_,y
    pla
    plp
    YKEEP
.endmacro
; The same with the slot in Y (the original's OBJ_X_LO,y): X is borrowed (slot.inc's XKEEP).
.macro YSTA f_, h_
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
    sta f_+h_,x
    XKEEP
.endmacro
.macro YADC f_, h_
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
    adc f_+h_,x
    XKEEP
.endmacro

; @original ClearPairAndStop05CB 70:B6A0
; WHAT IT DOES: Clears slots $11 and $12, stops with no hit box, OBJ_WORK_E 64, substate on (secret stage 02's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP. 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
ClearPairAndStop05CB:
.a8
.i8
    ldy #$11
    CALL VecClearObjectInY
    iny
    CALL VecClearObjectInY
    stz OBJ_HITBOX_ON,x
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
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
    rts

; @original FallThenBecome22_072C 70:BCB9
; WHAT IT DOES: Adds A to the Y speed and moves; two screens down the slot becomes kind $22 (secret stage 03's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP. 16-bit: none; the add is made on the incoming A and C (the entry takes the low byte and the carry from its caller, as SetFall's), so the high byte gets only the carry (left byte by byte).
; Entry: X object. Exit: as the last call, compare or load left them.
FallThenBecome22_072C:
.a8
.i8
    adc #$18
    WSTA OBJ_VY,0
    WLDA OBJ_VY,1
    adc #$00
    WSTA OBJ_VY,1
    CALL VecApplyVelocity
    WLDA OBJ_Y,1
    cmp #$02
    bcc FallThenBecome22_072C_at0
    CALL VecClearObject
FallThenBecome22_072C_at1:
    lda #$22
    sta OBJ_KIND,x
FallThenBecome22_072C_at0:
    rts

; @original ToState11WhenHit088A 70:ADD8
; WHAT IT DOES: In states the table allows, a hit of 5 or more: $B784, sound $54, state $11 (secret stage 04's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 31 33
; @disc bytes ToState11WhenHit088AAllowed 70:ADF8 24
ToState11WhenHit088A:
.a8
.i8
    ldy OBJ_STATE,x
    lda ToState11WhenHit088AAllowed,y
    beq @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    CALL ClearStageTimers
    lda #$54
    CALL VecSoundCommand
    lda #$11
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original SpawnWithRandom0B4C 70:BABD
; WHAT IT DOES: Every fourth count of OBJ_WORK_H: sound $19 and a kind $9A object with a random OBJ_WORK_E (secret stage 06's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnWithRandom0B4C:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$03
    bne @at0
    lda #$19
    CALL VecSoundCommand
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$9A
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_D,y
    CALL VecNextRandom
    and #$07
    sta OBJ_WORK_E,y
@at0:
    rts

; @original Frame44AndChannel0E0B 70:B6F7
; WHAT IT DOES: Frame $44, the water line off, no hit box, list channel $83, substate on (secret stage 08's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
Frame44AndChannel0E0B:
.a8
.i8
    lda #$44
    sta OBJ_FRAME,x
    stz LevelYHi
    stz RasterWaterWanted
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_HITBOX_ON,x
    phx
    lda #$83
    ldx #$05
    CALL VecStartListChannelKind2
    plx
    inc OBJ_SUBSTATE,x
    rts

; @original SpawnScattered0EBB 70:B728
; WHAT IT DOES: A kind $A9 object near this place, its work and X low random (Stage 09's overlay).
; HOW: The calls in turn.
; PORT: the words of the slot in Y through the Y* macros (X borrowed); routines of other files by CALL and JUMP. 16-bit: none; the random number is added to OBJ_X's low byte with no carry into the high byte (byte data).
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnScattered0EBB:
.a8
.i8
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$A9
    CALL VecStartObjectAtPlace
    CALL VecNextRandom
    and #$07
    sta OBJ_WORK_E,y
    lda #$10
    sta OBJ_SPRITE_ATTR,y
    CALL VecNextRandom
    and #$0F
    clc
    YADC OBJ_X,0
    YSTA OBJ_X,0
@at0:
    rts

; @original FallAndDropEmbers0EBD 71:C577
; WHAT IT DOES: Falls, cleared a screen down; every fourth count of OBJ_WORK_E drops a kind $9D object (Stage 09's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
FallAndDropEmbers0EBD:
.a8
.i8
    CALL VecApplyGravity
    CALL VecApplyVelocityY
    WLDA OBJ_Y,1
    cmp #$01
    bne @at0
    JUMP VecClearObject
@at0:
    lda OBJ_WORK_E,x
    and #$03
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$9D
    CALL VecStartObjectAtPlace
@at1:
    rts

; @original ListFaceThenNear0EBE 71:C826
; WHAT IT DOES: Plays the list at $C846 facing the player; within $60 dots state 3 (Stage 09's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 9
; @disc bytes List_0EBE_C846 71:C846 5
ListFaceThenNear0EBE:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List_0EBE_C846)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original PlaceAtRandom0EBF 71:D648
; WHAT IT DOES: Puts the object at a random place on the first screen from two tables (Stage 09's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses. 16-bit: OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 9
; @disc bytes PlaceAtRandom0EBFPlacesX 71:D66A 12 at=PlaceAtRandom0EBFPlacesY:8
PlaceAtRandom0EBF:
.a8
.i8
    CALL VecNextRandom
    and #$07
    tay
    lda PlaceAtRandom0EBFPlacesX,y
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    and #$00FF
    sta OBJ_X,x                 ; the table's byte as the word
    sep #$20
.a8
    plx
    CALL DriftWithScroll0EBF
    CALL VecNextRandom
    and #$03
    tay
    lda PlaceAtRandom0EBFPlacesY,y
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    rts

; @original LoadAndStart24_101B 70:B09C
; WHAT IT DOES: Loads the record facing left, OBJ_WORK_L half the start argument, a kind $24 object in the next slot (Stage 0A's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAndStart24_101B:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$01
    sta OBJ_FACING_LEFT,x
    lda OBJ_START_ARG,x
    lsr a
    sta OBJ_WORK_L,x
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$24
    CALL VecStartObjectAtPlace
    lda #$30
    sta OBJ_WORK_H,x
    rts

; @original SpawnAtStep101C 70:BC4D
; WHAT IT DOES: At animation step zTemp00: sound 6 and a kind $30 object with the facing and start argument zTemp01 (Stage 0A's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnAtStep101C:
.a8
.i8
    lda OBJ_ANIM_STEP,x
    cmp <zTemp00
    bne @at0
    lda #$06
    CALL VecSoundCommand
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$30
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda <zTemp01
    sta OBJ_START_ARG,y
@at0:
    rts

; @original SpawnInTurn101E 71:CDF4
; WHAT IT DOES: On this slot's frame of eight (slot less $11): sound $18 and a kind $9D object with the flip bits (Stage 0A's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnInTurn101E:
.a8
.i8
    lda <zWaveCounter
    and #$07
    sta <zTemp00
    txa
    sec
    sbc #$11
    cmp <zTemp00
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$18
    CALL VecSoundCommand
    lda #$9D
    CALL VecStartObjectAtPlace
    lda OBJ_SPRITE_FLIP,x
    sta OBJ_SPRITE_FLIP,y
@at0:
    rts

; @original LoadOrFallList10CC 70:BE6C
; WHAT IT DOES: In state 0 loads the record rising; later plays the list at $BE8C while falling (secret stage 0A's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses. 16-bit: a pointer or table word copied by one 16-bit load and store. 16-bit: none; OBJ_VY's high byte alone is stored (byte data).
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 67 69
; @disc bytes List_10CC_BE8C 70:BE8C 33
LoadOrFallList10CC:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$F6
    WSTA OBJ_VY,1
    rts
@at0:
    rep #$20
.a16
    lda #.loword(List_10CC_BE8C)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyGravity
    CALL VecApplyVelocityY
    rts

; @original NextRandomMove117D 71:C070
; WHAT IT DOES: The next count from a cycle, the player's side in OBJ_WORK_E and substate 1 or 2 at random (Stage 0B's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 11
; @disc bytes NextRandomMove117DCounts 71:C093 4
NextRandomMove117D:
.a8
.i8
    inc OBJ_WORK_F,x
    lda OBJ_WORK_F,x
    and #$03
    tay
    lda NextRandomMove117DCounts,y
    sta OBJ_WORK_D,x
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_WORK_E,x
    CALL VecNextRandom
    and #$01
    clc
    adc #$01
    sta OBJ_SUBSTATE,x
    rts

; @original ListSpeedThenCount117F 71:D553
; WHAT IT DOES: Plays the list at $D575, moving on new frames, until OBJ_WORK_D counts out (Stage 0B's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses. 16-bit: a pointer or table word copied by one 16-bit load and store. 16-bit: none; OBJ_VX's high byte alone is stored (byte data).
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 11
; @disc bytes ListSpeedThenCount117FSpeeds 71:D582 2
; @disc load stage 11
; @disc bytes List_117F_D575 71:D575 13
ListSpeedThenCount117F:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List_117F_D575)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bcc @at0
    ldy OBJ_FACING_LEFT,x
    lda ListSpeedThenCount117FSpeeds,y
    WSTA OBJ_VX,1
    CALL ProbeHeightCall117F_46F
@at0:
    dec OBJ_WORK_D,x
    bne @at1
    JUMP NextWaitToState3_117F
@at1:
    rts

; @original RunThenFall12DA 70:AF73
; WHAT IT DOES: The routine at $AA35 for point $10, $26, then a fall of $10 along Y (Stage 0C's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP. 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
RunThenFall12DA:
.a8
.i8
    lda #$10
    sta <zTemp08
    lda #$26
    sta <zTemp09
    CALL ContactWithPlayer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$0010
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocityY
    rts

; @original CountScriptAndChannel12DB 70:B06D
; WHAT IT DOES: Counts OBJ_WORK_D; at zero script $86 and list channel $A9, the count 96, state 1 (Stage 0C's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
CountScriptAndChannel12DB:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    phx
    lda #$86
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$A9
    ldx #$01
    CALL VecStartListChannelKind2
    plx
    lda #$60
    sta OBJ_WORK_D,x
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original LoadRiseAndScript12DB 70:B2C6
; WHAT IT DOES: Loads the record 32 dots up, stops, script $8A, OBJ_WORK_E 32 (Stage 0C's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP. 16-bit: none; the high bytes of OBJ_VY and OBJ_VX are stored and cleared on their own (byte data).
; Entry: X object. Exit: as the last call, compare or load left them.
LoadRiseAndScript12DB:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$E0
    WSTA OBJ_VY,1
    CALL VecApplyVelocityY
    WSTZ OBJ_VX,1
    WSTZ OBJ_VY,1
    phx
    lda #$8A
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    lda #$20
    sta OBJ_WORK_E,x
    rts

; @original ListThenWideBox12DB 70:B5C4
; WHAT IT DOES: Plays the list at $B5E5; then a tall hit box, no Y speed, substate on (Stage 0C's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: zTemp10, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 12
; @disc bytes List_12DB_B5E5 70:B5E5 15
ListThenWideBox12DB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List_12DB_B5E5)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$08
    sta OBJ_HITBOX_HALF_W,x
    lda #$2C
    sta OBJ_HITBOX_HALF_H,x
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
@at0:
    rts

; @original ListThenShoot12DD 71:C66A
; WHAT IT DOES: Plays the list at $C68A; then a rising kind $8B object in slot $30 and this one cleared (Stage 0C's overlay).
; HOW: The calls in turn.
; PORT: the words of the slot in Y through the Y* macros (X borrowed); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 12
; @disc bytes List_12DD_C68A 71:C68A 19
ListThenShoot12DD:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List_12DD_C68A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    ldy #$30
    CALL VecClearObjectInY
    lda #$8B
    CALL VecStartObjectAtPlace
    lda #$FC
    YSTA OBJ_VY,1
    CALL VecClearObject
@at0:
    rts

; @original MoveSoundThenWait12DE 71:C829
; WHAT IT DOES: Moves along Y while OBJ_WORK_E counts, sounding $46 at 12; then stops, state on (Stage 0C's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP. 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
MoveSoundThenWait12DE:
.a8
.i8
    CALL VecApplyVelocityY
    lda OBJ_WORK_E,x
    cmp #$0C
    bne @at0
    lda #$46
    CALL VecSoundCommand
@at0:
    dec OBJ_WORK_E,x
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
    lda #$20
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@at1:
    rts

; @original CountThenSpeed12DE 71:C84C
; WHAT IT DOES: Counts OBJ_WORK_E; then the state on and the X speed of the start argument, reversed when OBJ_WORK_D (Stage 0C's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses. 16-bit: CountThenSpeed12DESpeeds, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 12
; @disc bytes CountThenSpeed12DESpeeds 71:C86E 6
CountThenSpeed12DE:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    inc OBJ_STATE,x
    lda OBJ_START_ARG,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda CountThenSpeed12DESpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    lda OBJ_WORK_D,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original LoadWithCompanions12DE 71:CABC
; WHAT IT DOES: Loads the record, a kind $3B object in slot $11, list channel $84, script $8F, OBJ_WORK_F $B0 (Stage 0C's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadWithCompanions12DE:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy #$11
    CALL VecClearObjectInY
    lda #$3B
    CALL VecStartObjectAtPlace
    phx
    lda #$84
    ldx #$05
    CALL VecStartListChannelKind2
    lda #$8F
    ldx #$04
    CALL VecStartScriptSlotKind1
    plx
    lda #$B0
    sta OBJ_WORK_F,x
    rts

; @original SoundAndNextOfCycle12DE 71:CBF2
; WHAT IT DOES: Sound $7C, the animation restarted, OBJ_WORK_G 40, the next substate of a cycle (Stage 0C's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 12
; @disc bytes SoundAndNextOfCycle12DECycle 71:CC12 8
SoundAndNextOfCycle12DE:
.a8
.i8
    lda #$7C
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$28
    sta OBJ_WORK_G,x
    lda OBJ_WORK_H,x
    and #$07
    tay
    lda SoundAndNextOfCycle12DECycle,y
    sta OBJ_SUBSTATE,x
    inc OBJ_WORK_H,x
    rts

; @original ListThenLeap12DE 71:CCAC
; WHAT IT DOES: Plays the list at $CCCD; then leaps straight up, substate on (Stage 0C's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: zTemp10, OBJ_VX, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 12
; @disc bytes List_12DE_CCCD 71:CCCD 9
ListThenLeap12DE:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List_12DE_CCCD)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    stz OBJ_VX,x
    lda #$FB20
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LandAtA8_13FB 70:B3FF
; WHAT IT DOES: Falls to Y $A8: sound $72, held there, raster effect off, substate on (secret stage 0C's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP. 16-bit: OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
LandAtA8_13FB:
.a8
.i8
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_Y,y
    sec
    sbc #$00A8
    cmp #$0058                  ; C clear: Y from $A8 to $FF
    sep #$20
.a8
    bcs @at0
    lda #$72
    CALL VecSoundCommand
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$00A8
    sta OBJ_Y,y
    sep #$20
.a8
    stz <zRasterEffect
    stz <zRasterArg
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original CycleAndSpawn13FB 70:B725
; WHAT IT DOES: The next of a cycle in OBJ_WORK_I; a 3 starts a kind $42 object in slot $13; substate on (secret stage 0C's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 76 78
; @disc bytes CycleAndSpawn13FBCycle 70:B746 8
CycleAndSpawn13FB:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$07
    tay
    lda CycleAndSpawn13FBCycle,y
    sta OBJ_WORK_I,x
    cmp #$03
    bne @at0
    ldy #$13
    CALL VecClearObjectInY
    lda #$42
    CALL VecStartObjectAtPlace
@at0:
    inc OBJ_WORK_H,x
    inc OBJ_SUBSTATE,x
    rts

; @original ListThenRaster13FC 70:B89F
; WHAT IT DOES: Plays the list at $B8C2; then raster effect $0B from line $BF, a slow sink, substate on (secret stage 0C's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses. 16-bit: a pointer or table word copied by one 16-bit load and store. 16-bit: none; OBJ_VY's low byte alone is stored (byte data).
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 76 78
; @disc bytes List_13FC_B8C2 70:B8C2 5
ListThenRaster13FC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List_13FC_B8C2)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$0B
    sta <zRasterEffect
    lda #$BF
    sta <zRasterArg
    lda #$C0
    sta OBJ_WORK_E,x
    lda #$10
    WSTA OBJ_VY,0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original DissolveSinkThenBecome43_13FC 70:B8C7
; WHAT IT DOES: Dissolves patterns 0 to 5 while sinking and OBJ_WORK_E counts; then the slot becomes kind $43 (secret stage 0C's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
DissolveSinkThenBecome43_13FC:
.a8
.i8
    lda #$01
    sta OBJ_WORK_M,x
    lda #$00
    sta WorkByteA
    lda #$06
    sta WorkByteB
    CALL DissolveStep13FC0EA
    CALL VecApplyVelocityY
    dec OBJ_WORK_E,x
    bne @at0
    lda #$43
    sta OBJ_KIND,x
    stz OBJ_STATE,x
@at0:
    rts

; @original FollowSlot16UntilLow13FC 70:B92A
; WHAT IT DOES: In state 0 loads the record with frame $7B; later keeps slot $10's place and is cleared below $A8 (secret stage 0C's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP. 16-bit: OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
FollowSlot16UntilLow13FC:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$7B
    sta OBJ_FRAME,x
    rts
@at0:
    ldy #$10
    CALL VecCopyObjectPlaceBack
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_Y,y
    sec
    sbc #$00A8
    cmp #$0058                  ; C clear: Y from $A8 to $FF
    sep #$20
.a8
    bcs @at1
    CALL VecClearObject
@at1:
    rts

; @original LoadTurnAndRise13FC 70:BA56
; WHAT IT DOES: Loads the record, OBJ_WORK_K opposite the next slot's, moves 12 dots left and rises (secret stage 0C's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP. 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadTurnAndRise13FC:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_WORK_K+1,x
    clc
    adc #$80
    sta OBJ_WORK_K,x
    lda #$F4
    WSTA OBJ_VX,1
    CALL VecApplyVelocityX
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FE80
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    rts

; @original ListRiseUntil13FC_275 70:BA75
; WHAT IT DOES: Plays the list at $BA94 while moving along Y; above $20 the animation restarted and the state on.
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 76 78
; @disc bytes List_13FC_BA94 70:BA94 53
ListRiseUntil13FC_275:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List_13FC_BA94)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocityY
    WLDA OBJ_Y,0
    cmp #$20
    bcs @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @original ListRiseUntil13FD_15F 71:C15F
; WHAT IT DOES: Plays the list at $C17E while moving along Y; above $40 the animation restarted and the state on.
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 76 78
; @disc bytes List_13FD_C17E 71:C17E 53
ListRiseUntil13FD_15F:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List_13FD_C17E)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocityY
    WLDA OBJ_Y,0
    cmp #$40
    bcs @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @original AimWhenBothReady13FD 71:C2EB
; WHAT IT DOES: Once slots $11 and $12 are in substate 9: aims at the player, state on (secret stage 0C's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
AimWhenBothReady13FD:
.a8
.i8
    lda OBJ_SUBSTATE+17
    cmp #$09
    bne @at0
    lda OBJ_SUBSTATE+18
    cmp #$09
    bne @at0
    CALL VecAngleToPlayer
    sta OBJ_WORK_J,x
    lda #$01
    sta OBJ_WORK_D,x
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@at0:
    rts

; @original AccelerateUp18DB 70:B4F1
; WHAT IT DOES: Moves along Y while the speed grows upward; above Y $4C the substate on (Stage 10's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP. 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
AccelerateUp18DB:
.a8
.i8
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    sec
    sbc #$000C
    sta OBJ_VY,y
    sep #$20
.a8
    WLDA OBJ_Y,0
    cmp #$4C
    bcs @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SpawnInRow64_18DB 70:B7EE
; WHAT IT DOES: On even counts of OBJ_WORK_D, a kind $2E object in the first empty slot from $40, with the facing (Stage 10's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnInRow64_18DB:
.a8
.i8
    lda OBJ_WORK_D,x
    and #$01
    bne @at0
    ldy #$40
@at2:
    lda OBJ_KIND,y
    beq @at1
    iny
    cpy #$50
    bcc @at2
@at0:
    rts
@at1:
    CALL VecClearObjectInY
    lda #$2E
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    rts

; @original SoundAndClearThree18DC 70:B9BF
; WHAT IT DOES: Sound $92, the hit box off, slots $11 to $13 cleared, the animation restarted, substate on (Stage 10's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SoundAndClearThree18DC:
.a8
.i8
    stz OBJ_WORK_J,x
    lda #$92
    CALL VecSoundCommand
    stz OBJ_HITBOX_ON,x
    ldy #$11
@at0:
    CALL VecClearObjectInY
    iny
    cpy #$14
    bcc @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts

; @original LoadSpeedByFacingAndSlot18DC 70:BAEB
; WHAT IT DOES: Loads the record, X speed by facing and Y speed by slot from $30, moves, sound $4D (Stage 10's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses. 16-bit: none; the high bytes of OBJ_VX and OBJ_VY are stored on their own (byte data).
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 16
; @disc bytes LoadSpeedByFacingAndSlot18DCSpeedsX 70:BB0B 4 at=LoadSpeedByFacingAndSlot18DCSpeedsY:2
LoadSpeedByFacingAndSlot18DC:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    lda LoadSpeedByFacingAndSlot18DCSpeedsX,y
    WSTA OBJ_VX,1
    txa
    sec
    sbc #$30
    tay
    lda LoadSpeedByFacingAndSlot18DCSpeedsY,y
    WSTA OBJ_VY,1
    CALL VecApplyVelocity
    lda #$4D
    CALL VecSoundCommand
    rts

