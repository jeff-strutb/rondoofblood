; calls_b11.s: asm/rondo/object/calls_b11.s converted for the SA-1 (snes/game/CONVENTIONS.md): 20 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export MoveStopAtWall0B4C, StartAtCountWithSound0CAC, LoadRiser0EBF, ThrowOnTurn0F6C
.export WalkAndTurnEvery101B, FireWhenFacingPlayer101D, FollowPreviousWithSlot16_101E, PieceChannelByFrame10CB
.export SoundScriptAndPose10CC, ListFlyThenFall117E, RaiseSlot67_117F, DripWhenLow12DB
.export WaitForSlot18ThenList12DD, HomeOnAngle12DE, LoadAimThenList161D, ListSpiralOut16CC
.export HitInStates5To7_18DB, ChecksListThenNextState18DB, ListThenLaunch27_18DC, PieceChannelByFrame10CBFirst

.segment "CODE"
.a8
.i8

; A single byte of a word field (the original's lone OBJ_VX_HI store and the like) is reached with the slot doubled: WORD_X / WORD_Y double
; X / Y (the old value kept on the stack; A and every flag kept), XKEEP / YKEEP (slot.inc) put it back, A and every flag kept.
; Every access of a whole word is one 16-bit access.
.macro WORD_X
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
.endmacro
.macro WORD_Y
    phy
    php
    pha
    tya
    asl a
    tay
    pla
    plp
.endmacro


; AndVramWithMask088C (088C:4DB, 70:BCDB) is not converted: it only reads and writes the video chip (snes/game/hw/calls_b11.txt).

; @original MoveStopAtWall0B4C 70:BA43
; WHAT IT DOES: Moves along X; at a wall OBJ_WORK_E 96, the animation restarted, substate on (secret stage 06's overlay).
; HOW: The calls in turn. The velocity's sign is a 16-bit load of OBJ_VX (N); the two ROLs of the high byte are gone.
; Entry: X object. Exit: as the last call, compare or load left them.
MoveStopAtWall0B4C:
    .a8
    .i8
    CALL VecApplyVelocityX
    lda #$06
    sta <zProduct1
    lda #$22
    CALL VecProbeTerrain
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y                ; N the velocity's sign (the original's two ROLs take it from the high byte)
    sep #$20
    .a8
    bmi @sign
    ldy #$02
    bra @signdone
@sign:
    ldy #$00
@signdone:
    lda TileHit,y
    ora TileHit+1,y
    and #$02
    beq @at0
    lda #$60
    sta OBJ_WORK_E,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc load scene 5 0 49 51
; @disc bytes StartAtCountWithSound0CACCounts 70:B939 8
; @disc bytes StartAtCountWithSound0CACSounds 70:B941 4
; @original StartAtCountWithSound0CAC 70:B909
; WHAT IT DOES: At the table's counts of OBJ_WORK_E: a sound and a kind $2C object in slot $18 plus its place (secret stage 07's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
StartAtCountWithSound0CAC:
    .a8
    .i8
    ldy #$00
@at1:
    lda OBJ_WORK_E,x
    cmp StartAtCountWithSound0CACCounts,y
    beq @at0
    iny
    cpy #$08
    bcc @at1
    rts
@at0:
    phy
    tya
    and #$03
    tay
    lda StartAtCountWithSound0CACSounds,y
    CALL VecSoundCommand
    ply
    sty <zSpreadCount
    tya
    clc
    adc #$18
    tay
    CALL VecClearObjectInY
    lda #$2C
    CALL VecStartObjectAtPlace
    lda <zSpreadCount
    sta OBJ_WORK_D,y
    rts

; @disc load stage 9
; @disc bytes LoadRiser0EBFWaits 71:D640 8
; @original LoadRiser0EBF 71:D610
; WHAT IT DOES: Loads at a random place rising slowly, facing the player, with random work bytes (Stage 09's overlay).
; HOW: The calls in turn. OBJ_VY is set by one 16-bit store.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadRiser0EBF:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$8F
    sta OBJ_SPRITE_ATTR,x
    CALL PlaceAtRandom0EBF
    CALL VecNextRandom
    sta OBJ_WORK_J,x
    CALL VecNextRandom
    and #$03
    tay
    lda LoadRiser0EBFWaits,y
    sta OBJ_WORK_G,x
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FF40
    sta OBJ_VY,y
    sep #$20
    .a8
    rts

; @original ThrowOnTurn0F6C 70:B9A8
; WHAT IT DOES: On this object's turn of four, a kind $9B object eight dots down and right (secret stage 09's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ThrowOnTurn0F6C:
    .a8
    .i8
    lda <zWaveCounter
    and #$03
    sta <zTemp00
    lda OBJ_START_ARG,x
    and #$03
    cmp <zTemp00
    bne @at0
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$9B
    CALL VecStartObjectAtPlace
    SXY_KEEP
    lda #$08
    WORD_X
    sta OBJ_VX+1,x
    XKEEP
    CALL VecApplyVelocityX
    lda #$08
    WORD_X
    sta OBJ_VY+1,x
    XKEEP
    CALL VecApplyVelocityY
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    SXY_KEEP
@at0:
    rts

; @disc load stage 10
; @disc bytes WalkAndTurnEvery101BSteps 70:B0FC 2
; @disc bytes List101B_B0FE 70:B0FE 9
; @original WalkAndTurnEvery101B 70:B0CC
; WHAT IT DOES: Walks a step on each new frame, turning after as many steps as the start argument (Stage 0A's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
WalkAndTurnEvery101B:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List101B_B0FE)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at0
    ldy OBJ_WORK_E,x
    lda WalkAndTurnEvery101BSteps,y
    WORD_X
    sta OBJ_VX+1,x
    XKEEP
    CALL VecApplyVelocityX
    dec OBJ_WORK_L,x
    bne @at0
    lda OBJ_START_ARG,x
    sta OBJ_WORK_L,x
    lda OBJ_WORK_E,x
    eor #$01
    sta OBJ_WORK_E,x
@at0:
    CALL WaitThenState3_101B
    rts

; @disc bytes FireWhenFacingPlayer101DSpeeds 71:C3E0 2
; @original FireWhenFacingPlayer101D 71:C3B4
; WHAT IT DOES: Cleared unless facing the player; else loads, jumps by facing and lasts two counts (Stage 0A's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
FireWhenFacingPlayer101D:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecSideOfPlayer
    and #$01
    cmp OBJ_FACING_LEFT,x
    beq @at1
    JUMP VecClearObject
@at1:
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    lda FireWhenFacingPlayer101DSpeeds,y
    WORD_X
    sta OBJ_VX+1,x
    lda #$F6
    sta OBJ_VY+1,x
    XKEEP
    CALL VecApplyVelocity
    lda #$02
    sta OBJ_WORK_D,x
    rts
@at0:
    dec OBJ_WORK_D,x
    bne @at2
    JUMP VecClearObject
@at2:
    rts

; @disc bytes FollowPreviousWithSlot16_101EOffsets 71:CC5C 38
; @original FollowPreviousWithSlot16_101E 71:CC2B
; WHAT IT DOES: Keeps the previous slot's place; piece 0 offsets it by slot $10's frame and facing (Stage 0A's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
FollowPreviousWithSlot16_101E:
    .a8
    .i8
    lda OBJ_HITBOX_ON+16
    sta OBJ_HITBOX_ON,x
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    lda OBJ_WORK_D,x
    bne @at0
    lda OBJ_FRAME+16
    sec
    sbc #$01
    asl a
    tay
    lda FollowPreviousWithSlot16_101EOffsets,y
    WORD_X
    sta OBJ_VX+1,x
    lda FollowPreviousWithSlot16_101EOffsets+1,y
    sta OBJ_VY+1,x
    XKEEP
    lda OBJ_FACING_LEFT+16
    beq @at1
    CALL VecNegateVelocityX
@at1:
    CALL VecApplyVelocity
@at0:
    rts

; @disc load scene 5 0 67 69
; @disc bytes PieceChannelByFrame10CBChannels 70:B1A9 173
; @original PieceChannelByFrame10CB 70:B17B
; WHAT IT DOES: Counts OBJ_WORK_D, runs $B256 and $B26D; a kind $A5 piece shows the list channel its frame names (secret stage 0A's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
PieceChannelByFrame10CB:
    .a8
    .i8
    inc OBJ_WORK_D,x
    jsr PieceChannelByFrame10CBFirst
    CALL JumpByStateTable10CB26D
    phx
    lda OBJ_KIND,x
    cmp #$A5
    bne @at0
    lda OBJ_WORK_L,x
    bne @at0
    lda OBJ_FRAME,x
    beq @at0
    sec
    sbc #$01
    tay
    lda PieceChannelByFrame10CBChannels,y
    beq @at0
    clc
    adc #$81
    ldx #$05
    CALL VecStartListChannelKind2
@at0:
    plx
    rts

; @original PieceChannelByFrame10CBFirst 70:B256
; WHAT IT DOES: A piece in a state below 6 whose hit status has bit 7 set goes to state 6, substate 0 (secret stage 03's overlay; the code at 70:B256, which the disassembly has no routine for).
; HOW: Decoded from the disc image: the instructions of the original, one for one.
; Entry: X object. Exit: as the last instruction left them.
PieceChannelByFrame10CBFirst:
    .a8
    .i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original SoundScriptAndPose10CC 70:BBCA
; WHAT IT DOES: Sound $E8, script $B0, then frame $98 shot upward, substate on (secret stage 0A's overlay).
; HOW: The calls in turn. OBJ_VX and OBJ_VY are set by 16-bit stores.
; Entry: X object. Exit: as the last call, compare or load left them.
SoundScriptAndPose10CC:
    .a8
    .i8
    lda #$E8
    CALL VecSoundCommand
    phx
    lda #$B0
    ldx #$08
    CALL VecStartScriptSlotKind1
    plx
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    lda #$F800
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$20
    sta OBJ_WORK_E,x
    lda #$98
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
    rts

; @disc load stage 11
; @disc bytes List117E_C8BE 71:C8BE 17
; @original ListFlyThenFall117E 71:C88E
; WHAT IT DOES: Flies playing the list at $C8BE; type 2 falls, others count OBJ_WORK_F to the next state (Stage 0B's overlay).
; HOW: The calls in turn. OBJ_VY is one 16-bit add; its Z (the original's, from the high byte) is not read.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListFlyThenFall117E:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List117E_C8BE)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    lda OBJ_WORK_E,x
    cmp #$02
    bne @at0
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0020
    sta OBJ_VY,y
    sep #$20
    .a8
    rts
@at0:
    dec OBJ_WORK_F,x
    bne @at1
    inc OBJ_STATE,x
@at1:
    rts

; @original RaiseSlot67_117F 71:D72F
; WHAT IT DOES: Once the slot three on is empty, raises slot $43 two dots a call; at Y $9F cleared (Stage 0B's overlay).
; HOW: The calls in turn. OBJ_Y of slot 67 is one 16-bit subtract; Z from the high byte reproduced by an 8-bit load of OBJ_Y+135.
; Entry: X object. Exit: as the last call, compare or load left them.
RaiseSlot67_117F:
    .a8
    .i8
    lda OBJ_KIND+3,x
    bne @at0
    lda #$80
    sta OBJ_SPRITE_FLIP+67
    stz OBJ_HIT_TAKEN+67
    rep #$20
    .a16
    lda OBJ_Y+134
    sec
    sbc #$0002
    sta OBJ_Y+134
    sep #$20
    .a8
    lda OBJ_Y+135               ; Z from the high byte, as the original's SBC leaves it
    bne @at0
    lda OBJ_Y+134
    cmp #$9F
    bcs @at0
    lda #$9F
    sta OBJ_Y+134
    JUMP VecClearObject
@at0:
    rts

; @original DripWhenLow12DB 70:B6A1
; WHAT IT DOES: Low on the screen, every fourth count: sound $19 and a kind $2B drop at Y $BE (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
DripWhenLow12DB:
    .a8
    .i8
    WORD_X
    lda OBJ_Y+1,x
    XKEEP
    bne @at0
    WORD_X
    lda OBJ_Y,x
    XKEEP
    cmp #$A4
    bcc @at0
    lda OBJ_WORK_F,x
    and #$03
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$19
    CALL VecSoundCommand
    lda #$2B
    CALL VecStartObjectAtPlace
    lda #$BE
    WORD_Y
    sta OBJ_Y,y
    YKEEP
    CALL VecNextRandom
    and #$0F
    sta OBJ_WORK_D,y
@at0:
    rts

; @disc load stage 12
; @disc bytes List12DD_C445 71:C445 21
; @original WaitForSlot18ThenList12DD 71:C415
; WHAT IT DOES: Waits for slot $12 to drop past Y $50 (sound $7B), then the list at $C445, hit-tested, state on (Stage 0C's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
WaitForSlot18ThenList12DD:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    bne @at0
    lda OBJ_Y+37
    bne @at1
    lda OBJ_Y+36
    cmp #$50
    bcc @at1
    lda #$7B
    CALL VecSoundCommand
    inc OBJ_SUBSTATE,x
@at1:
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(List12DD_C445)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at2
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at2:
    rts

; @original HomeOnAngle12DE 71:C973
; WHAT IT DOES: Moves at angle OBJ_WORK_D turning toward OBJ_WORK_H; there, the state on (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
HomeOnAngle12DE:
    .a8
    .i8
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_H,x
    sta <zTemp02
    lda #$02
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    cmp OBJ_WORK_H,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @disc load stage 14
; @disc bytes List161D_C46A 71:C46A 17
; @original LoadAimThenList161D 71:C43A
; WHAT IT DOES: In state 0 appears 32 dots lower aimed at the player; later flies playing the list at $C46A (Stage 0E's overlay).
; HOW: The calls in turn. The speed zTemp00-01 and the list pointers are stored as words. 16-bit runs (rep #$20 / sep #$20): zTemp00, zTemp10.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAimThenList161D:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$20
    WORD_X
    sta OBJ_VY+1,x
    XKEEP
    CALL VecApplyVelocityY
    CALL VecAngleToPlayer
    pha
    rep #$20
    .a16
    lda #$0380
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(List161D_C46A)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    rts

; @disc load scene 5 0 82 84
; @disc bytes List16CC_BC9A 70:BC9A 11
; @original ListSpiralOut16CC 70:BC6B
; WHAT IT DOES: Moves at angle OBJ_WORK_F with a growing speed (OBJ_WORK_D-E), playing the list at $BC9A (secret stage 0E's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListSpiralOut16CC:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List16CC_BC9A)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_E,x
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    lda OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    lda OBJ_WORK_E,x
    clc
    adc #$08
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    adc #$00
    sta OBJ_WORK_D,x
    JUMP VecApplyVelocity

; @original HitInStates5To7_18DB 70:B183
; WHAT IT DOES: In states 5 to 7, once hit: state 8 and $500 points; a carry from the score runs $A6EC (Stage 10's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X object. Exit: as the last call, compare or load left them.
HitInStates5To7_18DB:
    .a8
    .i8
    lda OBJ_STATE,x
    cmp #$05
    bcc @at0
    cmp #$08
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$08
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rep #$20
    .a16
    lda #$0500
    sta <zTemp00
    sep #$20
    .a8
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @disc load stage 16
; @disc bytes ChecksListThenNextState18DBCycle 70:B6D9 16
; @disc bytes List18DB_B6E9 70:B6E9 9
; @original ChecksListThenNextState18DB 70:B6AA
; WHAT IT DOES: Runs $B6FE and $B71B and the list at $B6E9; when OBJ_WORK_E counts out, the next state of a cycle (Stage 10's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ChecksListThenNextState18DB:
    .a8
    .i8
    CALL SpawnAtRandom18DB
    CALL HealthByFirstHit18DB
    rep #$20
    .a16
    lda #.loword(List18DB_B6E9)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_WORK_F,x
    and #$0F
    tay
    lda ChecksListThenNextState18DBCycle,y
    sta OBJ_STATE,x
    inc OBJ_WORK_F,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @disc bytes List18DC_B969 70:B969 9
; @original ListThenLaunch27_18DC 70:B939
; WHAT IT DOES: Plays the list at $B969; then sound $4C and a kind $27 object in slot $33, substate on (Stage 10's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenLaunch27_18DC:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List18DC_B969)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$4C
    CALL VecSoundCommand
    ldy #$33
    CALL VecClearObjectInY
    lda #$27
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_J,x
    lda #$02
    sta OBJ_START_ARG,y
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    inc OBJ_SUBSTATE,x
@at0:
    rts

