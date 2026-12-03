; calls_b15.s: asm/rondo/object/calls_b15.s converted for the SA-1 (snes/game/CONVENTIONS.md): 30 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export FrameLandCall088A, TurnOrClearSlots12to15_088B, KeepLastPointLandSubstate0E0B, StartFifteenKind2B_0E0B
.export CountThenRecordClear0EBD, ListThenResetOther0EBD, AnimateThenDrift0EBE, AnimateThenStateThree0EBE
.export WaitFrameListThenState0EBF, FollowSlotZeroFor101C, ListThenHittable101D, KeepArgsThenClear101F
.export ChannelScriptThenClear101F, ListThenSound46_10CB, AnimateByWorkF10CD, PointCallThenCount117B
.export TurnToAttack117F, TurnToBackOff117F, FallToFloorA4_12DC, StateWhileOwner12DD
.export DriftThenPickBySide12DE, FallToFloor93_12DE, ListCallThenSubstate13FB, AnimateThenDrift161C
.export AnimateThenStateThree161C, TurnToAttack161D, TurnToBackOff161D, CountHitsThenState16CB
.export StateWhileOwner16CC, StateWhileOwner16CCStatesEntryBA7D

.segment "CODE"
.a8
.i8


; @original FrameLandCall088A 70:AF03
; WHAT IT DOES: Frame $0A; on landing runs $B784, counts the state on and runs $AF1E.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
FrameLandCall088A:
.a8
.i8
    lda #$0A
    sta OBJ_FRAME,x
    lda #$10
    sta OBJ_WORK_F,x
    lda #$04
    CALL VecStopOnLanding
    bcc @at0
    CALL ClearStageTimers
    inc OBJ_STATE,x
    CALL PlaySoundTwo
@at0:
    rts

; @original TurnOrClearSlots12to15_088B 70:B791
; WHAT IT DOES: Of slots $12-$15, those with OBJ_WORK_D 2 become kind $9C, the rest are cleared.
; HOW: The calls in turn.
; Entry: Exit: as the last call, compare or load left them.
TurnOrClearSlots12to15_088B:
.a8
.i8
    phx
    ldx #$12
@at2:
    lda OBJ_WORK_D,x
    cmp #$02
    bne @at0
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    bra @at1
@at0:
    CALL VecClearObject
@at1:
    inx
    cpx #$16
    bcc @at2
    plx
    rts

; @disc load scene 5 0 55 57
; @disc code KeepLastPointLandSubstate0E0BSubstates 70:B6E9 7 pick=B6F7:Frame44AndChannel0E0B,B718:ListChannelThenSlot80_0E0B,B735:ListAtFrame40Spawn0E0B,B769:WaitForSlotSpawn0E0B,B781:CountThenStartRow0E0B,B7B4:CountThenRasterOff0E0B,B7C6:DissolveThenBecome21_0E0B
; @original KeepLastPointLandSubstate0E0B 70:B6CD
; WHAT IT DOES: Sets PlayerKeepsLastPoint, stops on landing, then the substate's handler.
; HOW: The calls in turn.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the last call, compare or load left them.
KeepLastPointLandSubstate0E0B:
.a8
.i8
    lda #$01
    sta PlayerKeepsLastPoint
    lda #$04
    CALL VecStopOnLanding
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda KeepLastPointLandSubstate0E0BSubstates,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (zTemp00)

; @original StartFifteenKind2B_0E0B 70:B795
; WHAT IT DOES: Starts numbered kind $2B objects facing the same way in slots $20-$2E.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
StartFifteenKind2B_0E0B:
.a8
.i8
    ldy #$20
    stz <zTemp00
@at0:
    CALL VecClearObjectInY
    lda #$2B
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda <zTemp00
    sta OBJ_START_ARG,y
    inc <zTemp00
    iny
    cpy #$2F
    bcc @at0
    rts

; @original CountThenRecordClear0EBD 71:C268
; WHAT IT DOES: Runs $B22B; when OBJ_WORK_D runs out, records the event and clears.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenRecordClear0EBD:
.a8
.i8
    CALL LoadFrameByArgSet6_0EBB
    lda OBJ_WORK_D,x
    beq @at0
    dec OBJ_WORK_D,x
    bne @at0
    CALL VecRecordObjectEvent
    JUMP VecClearObject
@at0:
    rts

; @disc load stage 9
; @disc bytes List0EBD_C566 71:C566 17
; @original ListThenResetOther0EBD 71:C547
; WHAT IT DOES: At the end of the list at $C566 clears the start argument of the slot in OBJ_WORK_F; OBJ_WORK_G $80, state 1.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenResetOther0EBD:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List0EBD_C566)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    ldy OBJ_WORK_F,x
    lda #$00
    sta OBJ_START_ARG,y
    lda #$80
    sta OBJ_WORK_G,x
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @disc bytes AnimateThenDrift0EBESpeeds 71:CB84 2
; @original AnimateThenDrift0EBE 71:CB71
; WHAT IT DOES: Faces the player and animates; with carry set from that, moves across at the speed OBJ_WORK_E picks.
; HOW: The calls in turn.
; OBJ_Y low and OBJ_VX high are used alone by the original (byte data): reached with the slot doubled in X.
; Entry: X object. Exit: Y OBJ_WORK_E when it moved, else as the animation left it.
AnimateThenDrift0EBE:
.a8
.i8
    ldy #$00
    CALL FaceAndAnimate0EBE
    bcc @at0
    ldy OBJ_WORK_E,x
    lda AnimateThenDrift0EBESpeeds,y
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    plx
    CALL VecApplyVelocityX
@at0:
    rts

; @original AnimateThenStateThree0EBE 71:CCF2
; WHAT IT DOES: Runs the second frame list; at its end state 3 from the start.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
AnimateThenStateThree0EBE:
.a8
.i8
    ldy #$06
    CALL FaceAndAnimate0EBE
    bne @at0
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original WaitFrameListThenState0EBF 71:D444
; WHAT IT DOES: Animates for $1C counts, then state 2.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
WaitFrameListThenState0EBF:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    lda #$1C
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
    rts
@at0:
    ldy #$02
    CALL FaceAndAnimate0EBF
    dec OBJ_WORK_D,x
    bne @at1
    lda #$02
    sta OBJ_STATE,x
@at1:
    rts

; @original FollowSlotZeroFor101C 70:BDDF
; WHAT IT DOES: Stays by slot 0 for OBJ_WORK_D counts; cleared then, or in game sub-mode 4.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
FollowSlotZeroFor101C:
.a8
.i8
    lda <zGameSubMode
    cmp #$04
    bne @at0
    JUMP VecClearObject
@at0:
    ldy #$00
    CALL VecCopyObjectPlaceBack
    CALL VecApplyVelocity
    dec OBJ_WORK_D,x
    bne @at1
    JUMP VecClearObject
@at1:
    rts

; @disc load stage 10
; @disc bytes List101D_C4C9 71:C4C9 31
; @original ListThenHittable101D 71:C4B0
; WHAT IT DOES: Runs the list at $C4C9; at its end the object is hit-tested and the state counts on.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; The branch to the byte before the routine (an RTS) goes to the RTS added at @back1.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenHittable101D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List101D_C4C9)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @back1
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@back1:
    rts

; @original KeepArgsThenClear101F 71:D14A
; WHAT IT DOES: Fills 64 bytes at $7E00 with the start argument (a non-zero one also flips slot 0), records the event and clears.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
KeepArgsThenClear101F:
.a8
.i8
    lda OBJ_START_ARG,x
    beq @at0
    lda #$C0
    sta OBJ_SPRITE_FLIP
@at0:
    ldy #$00
    lda OBJ_START_ARG,x
@at1:
    sta OverlayRam7E00,y
    iny
    cpy #$40
    bne @at1
    CALL VecRecordObjectEvent
    JUMP VecClearObject

; @original ChannelScriptThenClear101F 71:D652
; WHAT IT DOES: Once zField92 is set, or in game sub-mode 0: list channel $88, script $82, and the object goes.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ChannelScriptThenClear101F:
.a8
.i8
    lda <zField92
    bne @at0
    lda <zGameSubMode
    beq @at0
    rts
@at0:
    lda #$88
    phx
    ldx #$06
    CALL VecStartListChannelKind2
    lda #$82
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    JUMP VecClearObject

; @disc load scene 5 0 67 69
; @disc bytes List10CB_B320 70:B320 99
; @original ListThenSound46_10CB 70:B304
; WHAT IT DOES: Runs $B383 and the list at $B320; at its end sound $46, OBJ_WORK_F cleared, substate on.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenSound46_10CB:
.a8
.i8
    CALL ScriptByFrameMatch10CB
    rep #$20
    .a16
    lda #.loword(List10CB_B320)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$46
    CALL VecSoundCommand
    stz OBJ_WORK_F,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc ptrs AnimateByWorkF10CDLists 71:C4C1 2
; @disc bytes List10CD_C4F3 71:C4F3 5
; @disc bytes List10CD_C4F8 71:C4F8 5
; @original AnimateByWorkF10CD 71:C439
; WHAT IT DOES: Runs the frame list OBJ_WORK_F picks, in sprite set 6.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: as the last call, compare or load left them.
AnimateByWorkF10CD:
.a8
.i8
    lda OBJ_WORK_F,x
    asl a
    tay
    rep #$20
    .a16
    lda AnimateByWorkF10CDLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$06
    sta OBJ_SPRITE_SET,x
    rts

; @original PointCallThenCount117B 70:B330
; WHAT IT DOES: Calls $AA35 with the point $1C,$1A, takes bits 1-2 off the player's push, and after OBJ_WORK_D counts the state goes on.
; HOW: The calls in turn.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: as the last call, compare or load left them.
PointCallThenCount117B:
.a8
.i8
    rep #$20
    .a16
    lda #$1A1C
    sta <zTemp08
    sep #$20
    .a8
    CALL ContactWithPlayer
    lda <zPlayerPush
    and #$F9
    sta <zPlayerPush
    dec OBJ_WORK_D,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original TurnToAttack117F 71:D43E
; WHAT IT DOES: Looks ahead (in OBJ_WORK_F the way to go); with carry clear and the player nearer than $50 across, state 3.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
TurnToAttack117F:
.a8
.i8
    CALL ListThenProbe117F
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_F,x
    CALL CountOnScreenToState4_117F
    bcs @at0
    CALL VecDistanceXToPlayer
    cmp #$50
    bcs @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original TurnToBackOff117F 71:D49F
; WHAT IT DOES: Looks ahead (in OBJ_WORK_F the way to go); with carry clear and the player at least $78 across, state 2.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
TurnToBackOff117F:
.a8
.i8
    CALL ListThenProbe117F
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_F,x
    CALL CountOnScreenToState4_117F
    bcs @at0
    CALL VecDistanceXToPlayer
    cmp #$78
    bcc @at0
    lda #$02
    sta OBJ_STATE,x
@at0:
    rts

; @original FallToFloorA4_12DC 70:BBF4
; WHAT IT DOES: Falls with gravity; at Y $A4 it stops there, carry set.
; HOW: The calls in turn.
; OBJ_Y low and OBJ_VX high are used alone by the original (byte data): reached with the slot doubled in X.
; Entry: X object. Exit: as the last call, compare or load left them.
FallToFloorA4_12DC:
.a8
.i8
    lda #$04
    sta <zProduct1
    lda #$22
    CALL VecProbeTerrain
    CALL VecApplyVelocity
    CALL VecApplyGravity
    phx
    txa
    asl a
    tax
    lda OBJ_Y,x
    plx
    cmp #$A4
    bcc @at0
    lda #$A4
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_Y,x
    plx
    sec
    rts
@at0:
    clc
    rts

; @disc load stage 12
; @disc code StateWhileOwner12DDStates 71:C053 3 pick=C059:LoadFrameByWorkD12DD,C073:OrbitByTrail12DD,C110:OrbitTurn12DD
; @original StateWhileOwner12DD 71:C037
; WHAT IT DOES: While slot $10 holds kind $2C the state's handler runs; else the object goes.
; HOW: The calls in turn.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the last call, compare or load left them.
StateWhileOwner12DD:
.a8
.i8
    lda OBJ_KIND+16
    cmp #$2C
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda StateWhileOwner12DDStates,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (zTemp00)

; @disc bytes DriftThenPickBySide12DEValues 71:C8F0 2
; @original DriftThenPickBySide12DE 71:C95A
; WHAT IT DOES: Moves across for OBJ_WORK_E counts, then picks OBJ_WORK_H by the player's side and the state counts on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
DriftThenPickBySide12DE:
.a8
.i8
    CALL VecApplyVelocityX
    dec OBJ_WORK_E,x
    bne @at0
    CALL VecSideOfPlayer
    lsr a
    and #$01
    tay
    lda DriftThenPickBySide12DEValues,y
    sta OBJ_WORK_H,x
    inc OBJ_STATE,x
@at0:
    rts

; @original FallToFloor93_12DE 71:CAF4
; WHAT IT DOES: Falls with gravity; at Y $93 it stops there, carry set.
; HOW: The calls in turn.
; OBJ_Y low and OBJ_VX high are used alone by the original (byte data): reached with the slot doubled in X.
; Entry: X object. Exit: as the last call, compare or load left them.
FallToFloor93_12DE:
.a8
.i8
    lda #$0A
    sta <zProduct1
    lda #$22
    CALL VecProbeTerrain
    CALL VecApplyVelocity
    CALL VecApplyGravity
    phx
    txa
    asl a
    tax
    lda OBJ_Y,x
    plx
    cmp #$93
    bcc @at0
    lda #$93
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_Y,x
    plx
    sec
    rts
@at0:
    clc
    rts

; @disc load scene 5 0 76 78
; @disc bytes List13FB_B6C5 70:B6C5 7
; @original ListCallThenSubstate13FB 70:B6AB
; WHAT IT DOES: Runs the list at $B6C5 and $B6CC; carry from it counts the substate on with the animation from the start.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: as the last call, compare or load left them.
ListCallThenSubstate13FB:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List13FB_B6C5)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL FallProbeToA8_13FB
    bcc @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc load stage 14
; @disc bytes AnimateThenDrift161CSpeeds 70:B81A 2
; @original AnimateThenDrift161C 70:B807
; WHAT IT DOES: Faces the player and animates; with carry set from that, moves across at the speed OBJ_WORK_E picks.
; HOW: The calls in turn.
; OBJ_Y low and OBJ_VX high are used alone by the original (byte data): reached with the slot doubled in X.
; Entry: X object. Exit: as the last call, compare or load left them.
AnimateThenDrift161C:
.a8
.i8
    ldy #$00
    CALL FaceAndAnimate161C
    bcc @at0
    ldy OBJ_WORK_E,x
    lda AnimateThenDrift161CSpeeds,y
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    plx
    CALL VecApplyVelocityX
@at0:
    rts

; @original AnimateThenStateThree161C 70:B988
; WHAT IT DOES: Runs the second frame list; at its end state 3 from the start.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
AnimateThenStateThree161C:
.a8
.i8
    ldy #$06
    CALL FaceAndAnimate161C
    bne @at0
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original TurnToAttack161D 71:C654
; WHAT IT DOES: Looks ahead (in OBJ_WORK_E the way to go); with carry clear and the player nearer than $4C across, state 3.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
TurnToAttack161D:
.a8
.i8
    CALL ListSpeedProbe161D
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_E,x
    CALL CountThenState4_161D
    bcs @at0
    CALL VecDistanceXToPlayer
    cmp #$4C
    bcs @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original TurnToBackOff161D 71:C6CA
; WHAT IT DOES: Looks ahead (in OBJ_WORK_E the way to go); with carry clear and the player at least $74 across, state 2.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
TurnToBackOff161D:
.a8
.i8
    CALL ListSpeedProbe161D
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_E,x
    CALL CountThenState4_161D
    bcs @at0
    CALL VecDistanceXToPlayer
    cmp #$74
    bcc @at0
    lda #$02
    sta OBJ_STATE,x
@at0:
    rts

; @disc load scene 5 0 82 84
; @disc code CountHitsThenState16CBStates 70:B169 6 pick=B20E:LoadThenStartRise,B226:JumpByPhaseTable16CB226,B453:TimeThenHome16CB,B539:JumpByPhaseTable16CB539,B5A8:JumpAwayThenLand,B61D:JumpByPhaseKeepingPoint16CB61D
; @original CountHitsThenState16CB 70:B14B
; WHAT IT DOES: Counts OBJ_WORK_J, runs $B175, $B195 and $B1F4, then the state's handler.
; HOW: The calls in turn.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the last call, compare or load left them.
CountHitsThenState16CB:
.a8
.i8
    inc OBJ_WORK_J,x
    CALL CountThenSpawnInState2
    CALL ShudderWhenHit16CB
    CALL StateFiveOnStatusBit7
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CountHitsThenState16CBStates,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (zTemp00)

; @disc code StateWhileOwner16CCStates 70:BA58 3 pick=BA5E:LoadByPieceSlot16CC,BA7D:StateWhileOwner16CCStatesEntryBA7D,BA86:CountThenHold16CC
; @original StateWhileOwner16CC 70:BA3C
; WHAT IT DOES: While slot $16 holds kind $23 the state's handler runs; else the object goes.
; HOW: The calls in turn.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the last call, compare or load left them.
StateWhileOwner16CC:
.a8
.i8
    lda OBJ_KIND+22
    cmp #$23
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda StateWhileOwner16CCStates,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (zTemp00)

; @original StateWhileOwner16CCStatesEntryBA7D 70:BA7D
; WHAT IT DOES: A handler of StateWhileOwner16CCStates that the disassembly has no routine of its own for (the code at 70:BA7D, decoded from the disc image).
; HOW: Decoded from the disc image: the instructions of the original, one for one.
; Entry: X object. Exit: as the last instruction left them.
StateWhileOwner16CCStatesEntryBA7D:
.a8
.i8
    dec OBJ_PAD_FORCE_FRAMES,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

