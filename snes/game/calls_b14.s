; calls_b14.s: asm/rondo/object/calls_b14.s converted for the SA-1 (snes/game/CONVENTIONS.md): 24 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export ListThenWait05CB, LoadFrameByArg05CC, FallThenLandCall088B, LoadScriptInStageFiveClear088C
.export LoadByPieceSlot09EC, LoadThenRideSlot10_09EC, ScriptByFrame0B4C, StartSevenKind26_0E0C
.export CallWhenLowAndDue0EBC, FaceAndAnimate0EBE, FaceAndAnimate0EBF, ClearOneEmptyOf20to27_0EBF
.export FaceCallStateTwelve0F6C, ListThenStateTwo101B, StartKind9BOnBeat101B, RestartIntoStateTwo101B
.export LandThenFrame74_101C, WakeWhenNear101F, SoundHitOffWait10CC, ClearUnlessScriptFive12DB
.export ListThenSubstate13FC, FaceAndAnimate161C, WaitThenScriptSound16CB, LoadByPieceSlot16CC

.segment "CODE"
.a8
.i8

; @disc load scene 5 0 22 24
; @disc bytes List05CB_B74D 70:B74D 9
; @original ListThenWait05CB 70:B734
; WHAT IT DOES: Runs $B706 and the list at $B74D; at its end a wait of $F0, substate on.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenWait05CB:
.a8
.i8
    CALL SinkToB8_05CB
    rep #$20
    .a16
    lda #.loword(List05CB_B74D)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$F0
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LoadFrameByArg05CC 70:BCD8
; WHAT IT DOES: In state 0 loads, with the start argument as the frame, in sprite set 6.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadFrameByArg05CC:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
@at0:
    rts

; @original FallThenLandCall088B 70:B4DD
; WHAT IT DOES: Moves and falls; above Y $18, or no longer rising, runs $B784 and the substate counts on.
; HOW: The calls in turn.
; 16-bit: the frame list pointer zTemp10-11, one 16-bit store; OBJ_VY's sign by a 16-bit load; OBJ_Y's low byte alone (the original compares
; that byte only) is byte data; both by the slot doubled in Y.
; Entry: X object. Exit: as the last call, compare or load left them.
FallThenLandCall088B:
.a8
.i8
    CALL VecApplyVelocity
    CALL VecApplyGravity
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp #$18
    bcc @at0
    rep #$20
    .a16
    lda OBJ_VY,y
    sep #$20
    .a8
    bmi @at1
@at0:
    CALL ClearStageTimers
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original LoadScriptInStageFiveClear088C 70:BBE6
; WHAT IT DOES: Loads and clears the object, with script $92 first when the stage asked for is 5.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadScriptInStageFiveClear088C:
.a8
.i8
    CALL VecLoadObjectRecord
    lda <zStageRequested
    cmp #$05
    bne @at0
    phx
    ldx #$05
    lda #$92
    CALL VecStartScriptSlotKind1
    plx
@at0:
    JUMP VecClearObject

; @disc load scene 5 0 37 39
; @disc bytes LoadByPieceSlot09ECValues 70:BA51 5
; @original LoadByPieceSlot09EC 70:BA3B
; WHAT IT DOES: Loads; OBJ_WORK_D by the slot counted from $20, frame $38 on from it.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadByPieceSlot09EC:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    sec
    sbc #$20
    tay
    lda LoadByPieceSlot09ECValues,y
    sta OBJ_WORK_D,x
    tya
    clc
    adc #$38
    sta OBJ_FRAME,x
    rts

; @disc bytes List09EC_BB33 70:BB33 13
; @original LoadThenRideSlot10_09EC 70:BB1A
; WHAT IT DOES: Loads in state 0; after it stays at slot $10's place running the list at $BB33.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadThenRideSlot10_09EC:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    rts
@at0:
    ldy #$10
    CALL VecCopyObjectPlaceBack
    rep #$20
    .a16
    lda #.loword(List09EC_BB33)
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @disc load scene 5 0 43 45
; @disc bytes ScriptByFrame0B4CScripts 70:BF09 3
; @original ScriptByFrame0B4C 70:BEF3
; WHAT IT DOES: On frames $48-$4A starts that frame's script in slot 5.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ScriptByFrame0B4C:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$48
    cmp #$03
    bcs @at0
    tay
    phx
    lda ScriptByFrame0B4CScripts,y
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
@at0:
    rts

; @original StartSevenKind26_0E0C 70:BD6E
; WHAT IT DOES: Starts numbered kind $26 objects in slots $18-$1E.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
StartSevenKind26_0E0C:
.a8
.i8
    ldy #$18
    stz <zTemp00
@at0:
    CALL VecClearObjectInY
    lda #$26
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_START_ARG,y
    inc <zTemp00
    iny
    cpy #$1F
    bcc @at0
    rts

; @original CallWhenLowAndDue0EBC 70:B8BE
; WHAT IT DOES: With OBJ_WORK_G 0 and OBJ_WORK_F at least $B8 runs $B3E4.
; HOW: The calls in turn.
; 16-bit: the frame list pointer zTemp10-11, one 16-bit store; OBJ_VY's sign by a 16-bit load; OBJ_Y's low byte alone (the original compares
; that byte only) is byte data; both by the slot doubled in Y.
; Entry: X object. Exit: as the last call, compare or load left them.
CallWhenLowAndDue0EBC:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp #$D8
    bcc @at0
@at0:
    lda OBJ_WORK_G,x
    bne @at1
    lda OBJ_WORK_F,x
    cmp #$B8
    bcc @at1
    CALL FallUpToSpeed7_0EBB
@at1:
    rts

; @disc load stage 9
; @disc ptrs FaceAndAnimate0EBELists 71:CB9B 4
; @disc bytes List0EBE_CBA3 71:CBA3 13
; @disc bytes List0EBE_CBB0 71:CBB0 13
; @disc bytes List0EBE_CBBD 71:CBBD 9
; @disc bytes List0EBE_CBC6 71:CBC6 11
; @original FaceAndAnimate0EBE 71:CB86
; WHAT IT DOES: Faces the player and runs that side's frame list.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
FaceAndAnimate0EBE:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
    .a16
    lda FaceAndAnimate0EBELists,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @disc ptrs FaceAndAnimate0EBFLists 71:D1B1 5
; @disc bytes List0EBF_D1BB 71:D1BB 13
; @disc bytes List0EBF_D1C8 71:D1C8 9
; @disc bytes List0EBF_D1D1 71:D1D1 9
; @disc bytes List0EBF_D1DA 71:D1DA 3
; @disc bytes List0EBF_D1DD 71:D1DD 7
; @original FaceAndAnimate0EBF 71:D19C
; WHAT IT DOES: Faces the player and runs that side's frame list.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
FaceAndAnimate0EBF:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
    .a16
    lda FaceAndAnimate0EBFLists,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original ClearOneEmptyOf20to27_0EBF 71:D57F
; WHAT IT DOES: Finds an empty slot in $20-$27 and clears it; carry set when there is one.
; HOW: The calls in turn.
; Entry: Exit: as the last call, compare or load left them.
ClearOneEmptyOf20to27_0EBF:
.a8
.i8
    ldy #$20
@at1:
    lda OBJ_KIND,y
    beq @at0
    iny
    cpy #$28
    bcc @at1
    clc
    rts
@at0:
    CALL VecClearObjectInY
    sec
    rts

; @original FaceCallStateTwelve0F6C 70:BFFD
; WHAT IT DOES: Faces the player, OBJ_WORK_D 1, runs $C35F and goes to state 12.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
FaceCallStateTwelve0F6C:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda #$01
    sta OBJ_WORK_D,x
    CALL ClearAnimationThenStepListC585
    lda #$0C
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @disc load stage 10
; @disc bytes List101B_B13A 70:B13A 65
; @original ListThenStateTwo101B 70:B124
; WHAT IT DOES: Runs the list at $B13A; at its end state 2.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenStateTwo101B:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List101B_B13A)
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

; @original StartKind9BOnBeat101B 70:B281
; WHAT IT DOES: When bits 1-3 of the wave counter are the start argument, starts kind $9B here in a free slot.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
StartKind9BOnBeat101B:
.a8
.i8
    lda <zWaveCounter
    lsr a
    and #$07
    cmp OBJ_START_ARG,x
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$9B
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original RestartIntoStateTwo101B 70:B7D8
; WHAT IT DOES: Clears OBJ_WORK_E, runs $B73B and starts state 2 with its animation from the start.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
RestartIntoStateTwo101B:
.a8
.i8
    stz OBJ_WORK_E,x
    CALL SpeedByPlayerSide101B
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts

; @original LandThenFrame74_101C 70:BEED
; WHAT IT DOES: On landing shows frame $74 for 6 counts, substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LandThenFrame74_101C:
.a8
.i8
    lda #$06
    CALL VecStopOnLanding
    bcc @at0
    lda #$74
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
    lda #$06
    sta OBJ_ANIM_TIMER,x
@at0:
    rts

; @original WakeWhenNear101F 71:D698
; WHAT IT DOES: With the player nearer than $50 across, the state counts on; OBJ_WORK_D $80, sprite attribute $10.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
WakeWhenNear101F:
.a8
.i8
    CALL VecDistanceXToPlayer
    cmp #$50
    bcs @at0
    inc OBJ_STATE,x
    lda #$80
    sta OBJ_WORK_D,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
@at0:
    rts

; @original SoundHitOffWait10CC 70:BCFD
; WHAT IT DOES: Sound $E6, hitbox off, raster stage 3, a wait of $40 in OBJ_WORK_E, substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SoundHitOffWait10CC:
.a8
.i8
    lda #$E6
    CALL VecSoundCommand
    stz OBJ_HITBOX_ON,x
    lda #$03
    sta <zRasterStage
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
    rts

; @original ClearUnlessScriptFive12DB 70:B08D
; WHAT IT DOES: Once script slot 3's kind is not 5: sets slot 0's OBJ_WORK_E and F, asks the mode (zModeEvents bit 0) and clears.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ClearUnlessScriptFive12DB:
.a8
.i8
    lda ScriptSlotKind+3
    cmp #$05
    beq @at0
    lda #$04
    sta OBJ_WORK_E
    lda #$10
    sta OBJ_WORK_F
    SMB_KEEP 0, <zModeEvents
    JUMP VecClearObject
@at0:
    rts

; @disc load scene 5 0 76 78
; @disc bytes List13FC_B85F 70:B85F 17
; @original ListThenSubstate13FC 70:B84B
; WHAT IT DOES: Runs $B6CC and the list at $B85F; at its end the substate counts on.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenSubstate13FC:
.a8
.i8
    CALL FallProbeToA8_13FB
    rep #$20
    .a16
    lda #.loword(List13FC_B85F)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc load stage 14
; @disc ptrs FaceAndAnimate161CLists 70:B831 4
; @disc bytes List161C_B839 70:B839 13
; @disc bytes List161C_B846 70:B846 13
; @disc bytes List161C_B853 70:B853 9
; @disc bytes List161C_B85C 70:B85C 11
; @original FaceAndAnimate161C 70:B81C
; WHAT IT DOES: Faces the player and runs that side's frame list.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
FaceAndAnimate161C:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
    .a16
    lda FaceAndAnimate161CLists,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original WaitThenScriptSound16CB 70:B267
; WHAT IT DOES: When OBJ_WORK_D runs out: script $82 in slot 5, substate on, sound $25.
; HOW: The calls in turn.
; The branch to the byte before the routine (an RTS) goes to the RTS added at @back1.
; Entry: X object. Exit: as the last call, compare or load left them.
WaitThenScriptSound16CB:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @back1
    phx
    lda #$82
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_SUBSTATE,x
    lda #$25
    CALL VecSoundCommand
    rts
@back1:
    rts

; @disc load scene 5 0 82 84
; @disc bytes LoadByPieceSlot16CCWaits 70:BA73 5
; @disc bytes LoadByPieceSlot16CCFrames 70:BA78 5
; @original LoadByPieceSlot16CC 70:BA5E
; WHAT IT DOES: Loads; OBJ_WORK_E and the frame by the slot, counted from $11.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadByPieceSlot16CC:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    sec
    sbc #$11
    tay
    lda LoadByPieceSlot16CCWaits,y
    sta OBJ_WORK_E,x
    lda LoadByPieceSlot16CCFrames,y
    sta OBJ_FRAME,x
    rts

