; Object calls, calls_b4: asm/rondo/object/calls_b4.s converted for the SA-1 (34 routines).
.p816
.include "state.inc"
.include "huc.inc"
.export AimAtPlayer088B, StartRow088B_543, StartRow088B_55B, LoadSpeedByWorkD088C, CountThenDraw0B4D, ListAndSink0CAC
.export ListThenWhenSlot24Gone0CAC, WaitForSlotSpawn0E0B, ListMoveCount0E0C_32D, LoadOrListThenClear0E0C, ListMoveCount0E0C_4E0, SpawnWithSoundAtRandom0E0C
.export FallListThenClear0EC0, SpeedByPlayerSide101B, StartRowAndClear101E, LandInFront117D, ListThenSubstate117D, LoadHitBoxAndSpawn117F
.export SoundE2AndClearNext117F, FaceByBitThenNear12DC, SpawnWhileEarly12DC, MoveYThenClearOffScreen12DE, RunThenCountClear12DE, ListThenState213FB_651
.export ListThenState213FB_6F0, NextSubstateByTable13FC, ListThenState213FC_515, LoadThenStateOrDrop13FD, FollowSource161B, SpawnFromCount32_16CB
.export CountThenScript97_16CB, LoadSpawnScript18DB, CountThenSound91_18DB, ListThenWait18DB, FaceByBitThenNear12DC_005

.segment "CODE"
.a8
.i8

; @original AimAtPlayer088B 70:B4F6
; WHAT IT DOES: Aims at the player at speed $0480, OBJ_WORK_B 36, substate on (secret stage 04's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
AimAtPlayer088B:
.a8
.i8
    CALL VecAngleToPlayer
    pha
    rep #$20
.a16
    lda #$0480
    sta <zTemp00
    sep #$20
.a8
    pla
    CALL VecSetVelocityFromAngle
    lda #$24
    sta OBJ_WORK_B,x
    inc OBJ_SUBSTATE,x
    rts

; @original StartRow088B_543 70:B543
; WHAT IT DOES: Starts 3 kind $2B objects at this place, each told its number in OBJ_WORK_D (secret stage 04's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
StartRow088B_543:
.a8
.i8
    CLY_KEEP
@at0:
    sty <zSpreadCount
    CALL VecFindFreeSlotFrom30
    lda #$2B
    CALL VecStartObjectAtPlace
    lda <zSpreadCount
    sta OBJ_WORK_D,y
    ldy <zSpreadCount
    iny
    cpy #$03
    bcc @at0
    rts

; @original StartRow088B_55B 70:B55B
; WHAT IT DOES: Starts 16 kind $2C objects at this place, each told its number in OBJ_WORK_D (secret stage 04's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
StartRow088B_55B:
.a8
.i8
    CLY_KEEP
@at0:
    sty <zSpreadCount
    CALL VecFindFreeSlotFrom20
    lda #$2C
    CALL VecStartObjectAtPlace
    lda <zSpreadCount
    sta OBJ_WORK_D,y
    ldy <zSpreadCount
    iny
    cpy #$10
    bcc @at0
    rts

; @original LoadSpeedByWorkD088C 70:B817
; WHAT IT DOES: Loads the record, takes the X speed and OBJ_WORK_F the table gives for OBJ_WORK_D, and moves (secret stage 04's overlay).
; HOW: Only the speed's high byte is stored (the low byte is left as it is, as the original), so that byte is reached 8-bit by the slot doubled in Y; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 31 33
; @disc bytes LoadSpeedByWorkD088CSpeeds 70:B82F 6
LoadSpeedByWorkD088C:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_WORK_D,x
    asl a
    tay
    lda LoadSpeedByWorkD088CSpeeds+1,y
    sta OBJ_WORK_F,x
    lda LoadSpeedByWorkD088CSpeeds,y
    phy
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    ply
    CALL VecApplyVelocityX
    rts

; @original CountThenDraw0B4D 71:C0CD
; WHAT IT DOES: Counts OBJ_WORK_D; at zero frame 5, tile script 6 plus the start argument, state on (secret stage 06's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenDraw0B4D:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG,x
    clc
    adc #$06
    CLY_KEEP
    CALL VecDrawTileScript
    inc OBJ_STATE,x
@at0:
    rts

; @original ListAndSink0CAC 70:B945
; WHAT IT DOES: Plays the frame list at $B8AB while sinking a dot a frame; from Y $70 the substate on (secret stage 07's overlay).
; HOW: OBJ_Y's low byte alone is counted up and compared with $70 (no carry into the high byte, as the original), so it is reached 8-bit through X doubled and put back; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 49 51
; @disc bytes Frames0CAC_0AB 70:B8AB 10
ListAndSink0CAC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames0CAC_0AB)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    phx
    txa
    asl a
    tax
    inc OBJ_Y,x
    lda OBJ_Y,x
    plx
    cmp #$70
    bcc @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ListThenWhenSlot24Gone0CAC 70:B95E
; WHAT IT DOES: Plays the frame list at $B8AB; once slot $18 is empty, the animation restarted and substate on (secret stage 07's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenWhenSlot24Gone0CAC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames0CAC_0AB)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_KIND+24
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original WaitForSlotSpawn0E0B 70:B769
; WHAT IT DOES: Frame $43; once slot $50's state byte is 0, slot $11 cleared, OBJ_WORK_D 96, substate on (secret stage 08's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
WaitForSlotSpawn0E0B:
.a8
.i8
    lda #$43
    sta OBJ_FRAME,x
    lda OBJ_KIND+80
    bne @at0
    ldy #$11
    CALL VecClearObjectInY
    lda #$60
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ListMoveCount0E0C_32D 70:BB2D
; WHAT IT DOES: Plays the frame list at $B972, moves with gravity and counts OBJ_WORK_E; at zero cleared (secret stage 08's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 55 57
; @disc bytes Frames0E0C_172 70:B972 22
ListMoveCount0E0C_32D:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames0E0C_172)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyGravity
    CALL VecApplyVelocityY
    dec OBJ_WORK_E,x
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original LoadOrListThenClear0E0C 70:BC78
; WHAT IT DOES: In state 0 loads the record; later plays the frame list at $BC91 and is cleared when it ends (secret stage 08's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc bytes Frames0E0C_491 70:BC91 24
LoadOrListThenClear0E0C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    rep #$20
.a16
    lda #.loword(Frames0E0C_491)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at1
    JUMP VecClearObject
@at1:
    rts

; @original ListMoveCount0E0C_4E0 70:BCE0
; WHAT IT DOES: Plays the frame list at $B972, moves with gravity and counts OBJ_WORK_E; at zero the state counted on (secret stage 08's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
ListMoveCount0E0C_4E0:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames0E0C_172)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocityY
    CALL VecApplyGravity
    dec OBJ_WORK_E,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original SpawnWithSoundAtRandom0E0C 70:BEC1
; WHAT IT DOES: One frame in 16: sound $13 and a kind $9B object in a free slot (secret stage 08's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnWithSoundAtRandom0E0C:
.a8
.i8
    CALL VecNextRandom
    and #$0F
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$13
    CALL VecSoundCommand
    lda #$9B
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original FallListThenClear0EC0 71:D9DC
; WHAT IT DOES: Attribute $8B, moves along Y, plays the frame list at $D9F5 and is cleared when it ends (Stage 09's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 9
; @disc bytes Frames0EC0_1F5 71:D9F5 50
FallListThenClear0EC0:
.a8
.i8
    lda #$8B
    sta OBJ_SPRITE_ATTR,x
    CALL VecApplyVelocityY
    rep #$20
.a16
    lda #.loword(Frames0EC0_1F5)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original SpeedByPlayerSide101B 70:B73B
; WHAT IT DOES: Faces the player and takes the X speed of that side and OBJ_WORK_E (Stage 0A's overlay).
; HOW: The speed is one word of the table stored in one 16-bit store to OBJ_VX, X doubled for it (X, C and Y kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: Y the table index (the side bit eor OBJ_WORK_E, doubled; two callers pass it into
; MoveAndLand), C that eor's bit 7, A the X speed's low byte, N and Z from it. X kept.
; @disc load stage 10
; @disc bytes SpeedByPlayerSide101BSpeeds 70:B755 24
SpeedByPlayerSide101B:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    eor OBJ_WORK_E,x
    asl a
    tay
    php
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda SpeedByPlayerSide101BSpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    plp
    lda SpeedByPlayerSide101BSpeeds,y
    rts

; @original StartRowAndClear101E 71:CB6C
; WHAT IT DOES: Starts kind $C3 objects at this place in slots $11 to $18 with its flip bits, then clears itself (Stage 0A's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
StartRowAndClear101E:
.a8
.i8
    ldy #$11
@at0:
    CALL VecClearObjectInY
    lda #$C3
    CALL VecStartObjectAtPlace
    lda OBJ_SPRITE_FLIP,x
    sta OBJ_SPRITE_FLIP,y
    iny
    cpy #$19
    bcc @at0
    JUMP VecClearObject

; @original LandInFront117D 71:C029
; WHAT IT DOES: Runs $BBD8 and falls with a front probe; on landing OBJ_WORK_G 12, frame $3B, substate on (Stage 0B's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LandInFront117D:
.a8
.i8
    CALL LandOnRowThenDebris117C
    lda #$0C
    CALL VecStopOnLandingFrontColumn
    bcc @at0
    lda #$0C
    sta OBJ_WORK_G,x
    lda #$3B
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ListThenSubstate117D 71:C13E
; WHAT IT DOES: Plays the frame list at $C155; when it ends, the animation restarted and substate on (Stage 0B's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 11
; @disc bytes Frames117D_155 71:C155 6
ListThenSubstate117D:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames117D_155)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LoadHitBoxAndSpawn117F 71:D05A
; WHAT IT DOES: Loads the record, hit-tested, OBJ_WORK_E 96, a kind $3D object in the next slot (Stage 0B's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadHitBoxAndSpawn117F:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda #$60
    sta OBJ_WORK_E,x
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$3D
    CALL VecStartObjectAtPlace
    rts

; @original SoundE2AndClearNext117F 71:D694
; WHAT IT DOES: The hit box off, sound $E2, the next slot cleared, OBJ_WORK_D 64, substate on (Stage 0B's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SoundE2AndClearNext117F:
.a8
.i8
    stz OBJ_HITBOX_ON,x
    lda #$E2
    CALL VecSoundCommand
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
    rts

; @original FaceByBitThenNear12DC 70:BD0F
; WHAT IT DOES: Faces by A's bit 0; unless $BCDB leaves C set, an object $70 dots or more from the player goes to state 2 (Stage 0C's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
FaceByBitThenNear12DC:
.a8
.i8
    and #$01
    sta OBJ_FACING_LEFT,x
FaceByBitThenNear12DC_005:
    CALL CountToState4_12DC
    bcs FaceByBitThenNear12DC_at0
    CALL VecDistanceXToPlayer
    cmp #$70
    bcc FaceByBitThenNear12DC_at0
    lda #$02
    sta OBJ_STATE,x
FaceByBitThenNear12DC_at0:
    rts

; @original SpawnWhileEarly12DC 70:BDAF
; WHAT IT DOES: In the first five animation steps, every eighth count of OBJ_WORK_H starts a kind $2E object (Stage 0C's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnWhileEarly12DC:
.a8
.i8
    lda OBJ_ANIM_STEP,x
    cmp #$05
    bcs @at0
    lda OBJ_WORK_H,x
    and #$07
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$2E
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original MoveYThenClearOffScreen12DE 71:C9A3
; WHAT IT DOES: Moves along Y; off the screen above, or below and still falling, the object is cleared (Stage 0C's overlay).
; HOW: Only the high bytes of OBJ_Y and OBJ_VY are tested (the screen page; the sign), so they are read 8-bit by the slot doubled in Y; routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
MoveYThenClearOffScreen12DE:
.a8
.i8
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    beq @at0
    bpl @at1
    JUMP VecClearObject
@at1:
    lda OBJ_VY+1,y
    bmi @at0
    JUMP VecClearObject
@at0:
    rts

; @original RunThenCountClear12DE 71:CE48
; WHAT IT DOES: Runs $CE5E over patterns 4 to $11 while OBJ_WORK_G counts; at zero the object is cleared (Stage 0C's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
RunThenCountClear12DE:
.a8
.i8
    lda #$04
    sta WorkByteA
    lda #$12
    sta WorkByteB
    CALL DissolveStep12DE65E
    dec OBJ_WORK_G,x
    bne @at0
    CALL VecClearObject
@at0:
    rts

; @original ListThenState213FB_651 70:B651
; WHAT IT DOES: Plays the frame list at $B667; when it ends, state 2 with substate 0 (secret stage 0C's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 76 78
; @disc bytes Frames13FB_667 70:B667 18
ListThenState213FB_651:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames13FB_667)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original ListThenState213FB_6F0 70:B6F0
; WHAT IT DOES: Plays the frame list at $B706; when it ends, state 2 with substate 0 (secret stage 0C's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc bytes Frames13FB_706 70:B706 10
ListThenState213FB_6F0:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames13FB_706)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original NextSubstateByTable13FC 70:BC05
; WHAT IT DOES: The animation restarted, the substate the table gives for OBJ_WORK_L; substate 1 sounds $26 (secret stage 0C's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc bytes NextSubstateByTable13FCNext 70:BC1E 4
NextSubstateByTable13FC:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    ldy OBJ_WORK_L,x
    lda NextSubstateByTable13FCNext,y
    sta OBJ_SUBSTATE,x
    cmp #$01
    bne @at0
    lda #$26
    CALL VecSoundCommand
@at0:
    rts

; @original ListThenState213FC_515 70:BD15
; WHAT IT DOES: Plays the frame list at $BD2B; when it ends, state 2 with substate 0 (secret stage 0C's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc bytes Frames13FC_52B 70:BD2B 16
ListThenState213FC_515:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames13FC_52B)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original LoadThenStateOrDrop13FD 71:C2D4
; WHAT IT DOES: Loads the record; a start argument means state 3, else the object is put at Y $70 (secret stage 0C's overlay).
; HOW: OBJ_Y is set with one 16-bit store ($0070) by the slot doubled in Y; routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadThenStateOrDrop13FD:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    beq @at0
    lda #$03
    sta OBJ_STATE,x
    rts
@at0:
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0070
    sta OBJ_Y,y
    sep #$20
.a8
    rts

; @original FollowSource161B 70:B303
; WHAT IT DOES: Keeps the place of the slot OBJ_WORK_D names: cleared once it is empty, state on once it is not kind $2C (Stage 0E's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
FollowSource161B:
.a8
.i8
    ldy OBJ_WORK_D,x
    CALL VecCopyObjectPlaceBack
    lda OBJ_KIND,y
    bne @at0
    JUMP VecClearObject
@at0:
    cmp #$2C
    beq @at1
    inc OBJ_STATE,x
@at1:
    rts

; @original SpawnFromCount32_16CB 70:B58F
; WHAT IT DOES: From OBJ_WORK_D 32, on even counts of OBJ_WORK_J starts a kind $22 object (secret stage 0E's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnFromCount32_16CB:
.a8
.i8
    lda OBJ_WORK_D,x
    cmp #$20
    bcc @at0
    lda OBJ_WORK_J,x
    and #$01
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$22
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original CountThenScript97_16CB 70:B66F
; WHAT IT DOES: Counts OBJ_WORK_D; at zero script $97 starts, the count 192, substate on (secret stage 0E's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenScript97_16CB:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    phx
    lda #$97
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    lda #$C0
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LoadSpawnScript18DB 70:B1D2
; WHAT IT DOES: Loads the record, starts a kind $25 object in slot $11 and script $82 (Stage 10's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadSpawnScript18DB:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy #$11
    CALL VecClearObjectInY
    lda #$25
    CALL VecStartObjectAtPlace
    phx
    lda #$82
    ldx #$08
    CALL VecStartScriptSlotKind1
    plx
    rts

; @original CountThenSound91_18DB 70:B327
; WHAT IT DOES: Counts OBJ_WORK_E; at zero sound $91 and the substate the table gives for OBJ_WORK_F (Stage 10's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 16
; @disc bytes CountThenSound91_18DBNext 70:B33E 16
CountThenSound91_18DB:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$91
    CALL VecSoundCommand
    lda OBJ_WORK_F,x
    and #$0F
    tay
    lda CountThenSound91_18DBNext,y
    sta OBJ_SUBSTATE,x
@at0:
    rts

; @original ListThenWait18DB 70:B4CA
; WHAT IT DOES: Plays the frame list at $B4E0; when it ends, OBJ_WORK_E 48 and substate on (Stage 10's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc bytes Frames18DB_4E0 70:B4E0 18
ListThenWait18DB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames18DB_4E0)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$30
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts
