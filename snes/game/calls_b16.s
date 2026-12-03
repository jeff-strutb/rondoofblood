; calls_b16.s: asm/rondo/object/calls_b16.s converted for the SA-1 (snes/game/CONVENTIONS.md): 30 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export StateSixteenWhenHit088A, FallOrRun088A, CountThenStartRow0E0B, FallWithoutPrevious0EBC
.export DoorRouteByHit0EBD, AnimateThenLeapAcross0EBE, TurnBackAtRandom0EBF, RunThenNewCourse0EBF
.export PointCallThenCount0EC0, FaceHopStateTen0F6C, ListSpawnTwice101C, CloseDoorOnScreen7_101D
.export LeadTrail101D, OrbitByTrail101E, TouchThenTurn117B, PatrolList0_117E
.export PatrolList3_117E, TurnToAttack117E, LeadTrail12DC, LandThenHittable12DC
.export FallListThenWait12DC, AnimateByWorkDThenState12DE, LandThenHittable12DE, FallListThenWait12DE
.export AnimateThenLeapAcross161C, ChannelByFrame18DB, FaceThenSubstate18DB, FaceThenSubstate18DBSubstatesEntryB2D5
.export FallWithoutPrevious0EBCStatesEntryBFFF, TurnBackAtRandom0EBFStepD2C9

.segment "CODE"
.a8
.i8


; @original StateSixteenWhenHit088A 70:AE10
; WHAT IT DOES: Hit outside states 16 and 18: sound $54, runs $B791, stops and goes to state 16.
; HOW: OBJ_VX and OBJ_VY are zeroed as 16-bit words (A is loaded next); the slot doubled once in Y.
; Entry: X object. Exit: as the last call, compare or load left them.
StateSixteenWhenHit088A:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$10
    beq @at0
    cmp #$12
    beq @at0
    lda #$54
    CALL VecSoundCommand
    CALL TurnOrClearSlots12to15_088B
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$10
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original FallOrRun088A 70:AEDF
; WHAT IT DOES: Frame $0A; first falls until it is on the first screen (Y high byte 0), then runs $AF03 each time.
; HOW: OBJ_Y's high byte alone is tested (byte data); the slot doubled once in Y.
; Entry: X object. Exit: as the last call, compare or load left them.
FallOrRun088A:
.a8
.i8
    lda #$0A
    sta OBJ_FRAME,x
    lda OBJ_SUBSTATE,x
    bne @at0
    CALL VecApplyGravity
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @at1
    inc OBJ_SUBSTATE,x
@at1:
    rts
@at0:
    CALL FrameLandCall088A
    lda OBJ_STATE,x
    cmp #$01
    beq @at1
    rts

; @original CountThenStartRow0E0B 70:B781
; WHAT IT DOES: When OBJ_WORK_D runs out: runs $B795, frame 0, a new count of $40, substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenStartRow0E0B:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    CALL StartFifteenKind2B_0E0B
    stz OBJ_FRAME,x
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc load stage 9
; @disc code FallWithoutPrevious0EBCStates 70:BE41 7 pick=BE4F:StartChainAfter0EBC,BEF6:ChainWait0EBC,BF2E:ChainFall0EBC,BF87:ChainSwing0EBC,BFC6:ChainEnd0EBC,BFFF:FallWithoutPrevious0EBCStatesEntryBFFF,C000:ShatterEleven0EBD
; @original FallWithoutPrevious0EBC 70:BE1F
; WHAT IT DOES: With the previous slot empty falls at 4; else runs $BDFF and the state's handler.
; HOW: OBJ_VY's high byte alone is stored (byte data); the handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the last call, compare or load left them.
FallWithoutPrevious0EBC:
.a8
.i8
    lda OBJ_KIND-1,x
    bne @at0
    txa
    asl a
    tay
    lda #$04
    sta OBJ_VY+1,y
    JUMP VecApplyVelocityY
@at0:
    CALL ToState6WhenHitOrAway0EBC
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda FallWithoutPrevious0EBCStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original FallWithoutPrevious0EBCStatesEntryBFFF 70:BFFF
; WHAT IT DOES: A handler of FallWithoutPrevious0EBCStates that the disassembly has no routine of its own for (the code at 70:BFFF, decoded from the disc image).
; HOW: Decoded from the disc image: the instructions of the original, one for one.
; Entry: X object. Exit: as the last instruction left them.
FallWithoutPrevious0EBCStatesEntryBFFF:
.a8
.i8
    rts

; @original DoorRouteByHit0EBD 71:C27C
; WHAT IT DOES: A flagged door: while it is not held and the player is ready, a weak hit takes the route in the start argument.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
DoorRouteByHit0EBD:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda StageDoorHeld
    eor #$01
    and PlayerDoorReady
    beq @at1
    lda OBJ_HIT_TAKEN,x
    beq @at1
    cmp #$03
    bcs @at1
    lda #$80
    ora OBJ_START_ARG,x
    sta <zField8C
    lda #$02
    sta <zField82
    lda #$03
    sta <zSubStep
@at1:
    rts

; @disc bytes AnimateThenLeapAcross0EBESpeeds 71:CCE5 2
; @original AnimateThenLeapAcross0EBE 71:CCB6
; WHAT IT DOES: At the end of the list leaps toward the farther half of the screen, substate on.
; HOW: OBJ_X's low byte alone is rotated (byte data); OBJ_VX = speed * 256 and OBJ_VY = $FD00 are each one 16-bit store (the speed built in B with xba); the slot doubled once in Y.
; Entry: X object. Exit: as the last call, compare or load left them.
AnimateThenLeapAcross0EBE:
.a8
.i8
    ldy #$04
    CALL FaceAndAnimate0EBE
    bne @at0
    txa
    asl a
    tay
    lda OBJ_X,y
    rol a
    rol a
    and #$01
    eor #$01
    sta <zBurstCount
    ldy <zBurstCount
    lda AnimateThenLeapAcross0EBESpeeds,y
    xba
    txa
    asl a
    tay
    lda #$00
    rep #$20
    .a16
    sta OBJ_VX,y
    lda #$FD00
    sta OBJ_VY,y
    sep #$20
    .a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original TurnBackAtRandom0EBF 71:D234
; WHAT IT DOES: Keeps the facing, picks OBJ_WORK_I from the distance to the player, runs $D25D, turns the velocity back, runs $D2C9; substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
TurnBackAtRandom0EBF:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_K,x
    CALL VecPlayerDistanceSum
    and #$0F
    sta OBJ_WORK_I,x
    CALL SpeedRowByWorkI0EBF
    CALL VecNegateVelocityX
    CALL VecNegateVelocityY
    jsr TurnBackAtRandom0EBFStepD2C9
    lda #$0C
    sta OBJ_WORK_D,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts

; @original TurnBackAtRandom0EBFStepD2C9 71:D2C9
; WHAT IT DOES: Halves both speeds: each high byte shifts right one place into its low byte (Stage 09's overlay; the code at 71:D2C9, which the disassembly has no routine for).
; HOW: Both velocities halved with the sign kept as 16-bit arithmetic right shifts (cmp #$8000 / ror a): C and N as the original; Z is of the word (every caller loads A next).
; Entry: X object. Exit: as the last instruction left them.
TurnBackAtRandom0EBFStepD2C9:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    cmp #$8000
    ror a
    sta OBJ_VX,y
    lda OBJ_VY,y
    cmp #$8000
    ror a
    sta OBJ_VY,y
    sep #$20
    .a8
    rts

; @original RunThenNewCourse0EBF 71:D2DE
; WHAT IT DOES: Animates and moves for OBJ_WORK_D counts; then sound $C7, $D25D, a new count of $18-$97 in OBJ_WORK_J, substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
RunThenNewCourse0EBF:
.a8
.i8
    ldy #$04
    CALL FaceAndAnimate0EBF
    CALL VecApplyVelocity
    dec OBJ_WORK_D,x
    bne @at0
    lda #$C7
    CALL VecSoundCommand
    CALL SpeedRowByWorkI0EBF
    CALL VecNextRandom
    and #$7F
    clc
    adc #$18
    sta OBJ_WORK_J,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original PointCallThenCount0EC0 71:DC1D
; WHAT IT DOES: Calls $AA35 with the point $30,$16 and $DC93 with A $BC; after OBJ_WORK_E counts the state goes on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
PointCallThenCount0EC0:
.a8
.i8
    lda #$30
    sta <zTemp08
    lda #$16
    sta <zTemp09
    CALL ContactWithPlayer
    lda #$BC
    CALL FloatToLine0EC0
    dec OBJ_WORK_E,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original FaceHopStateTen0F6C 70:BF70
; WHAT IT DOES: Faces the player, starts a hop, runs $BF97, OBJ_WORK_D $0E, runs $C35F and goes to state 10.
; HOW: OBJ_VY = $FD80 is one 16-bit store (A = $FD reproduced by xba); the slot doubled once in Y.
; Entry: X object. Exit: as the last call, compare or load left them.
FaceHopStateTen0F6C:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    stz OBJ_SUBSTATE,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FD80
    sta OBJ_VY,y
    sep #$20
    .a8
    xba
    CALL SpeedByDistance0F6C
    lda #$0E
    sta OBJ_WORK_D,x
    CALL ClearAnimationThenStepListC585
    lda #$0A
    sta OBJ_STATE,x
    rts

; @disc load stage 10
; @disc bytes List101C_BBFC 70:BBFC 81
; @original ListSpawnTwice101C 70:BBDA
; WHAT IT DOES: Runs the list at $BBFC; on each new frame calls $BC4D twice, with 3,1 and with $18,0 in zTemp00-01.
; HOW: The list pointer and the two spawn offsets ($0103, $0018) are one 16-bit store each. The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListSpawnTwice101C:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List101C_BBFC)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at0
    rep #$20
    .a16
    lda #$0103
    sta <zTemp00
    sep #$20
    .a8
    CALL SpawnAtStep101C
    rep #$20
    .a16
    lda #$0018
    sta <zTemp00
    sep #$20
    .a8
    CALL SpawnAtStep101C
@at0:
    rts

; @original CloseDoorOnScreen7_101D 71:C480
; WHAT IT DOES: On screen 7: holds the scroll there, starts the list channels and script $8A, holds the door, substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
CloseDoorOnScreen7_101D:
.a8
.i8
    lda ScrollXHiScreen
    cmp #$07
    bne @at0
    lda #$07
    sta ScrollXMinHi
    phx
    lda #$86
    ldx #$05
    CALL VecStartListChannelKind2
    lda <zCharacter
    beq @at1
    lda #$87
    ldx #$04
    CALL VecStartListChannelKind2
@at1:
    lda #$8A
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$01
    sta StageDoorHeld
    plx
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LeadTrail101D 71:C7DA
; WHAT IT DOES: Counts OBJ_WORK_H, runs three of the overlay's steps, moves the $80-byte trail at $C7FC along one and puts OBJ_WORK_E plus OBJ_WORK_D at its head.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LeadTrail101D:
.a8
.i8
    inc OBJ_WORK_H,x
    CALL HalveWorkKOnHit101E
    CALL HitToState5_101E
    CALL JumpByStateTable101E094
    ldy #$7F
@at0:
    lda OverlayRamC7FC-1,y
    sta OverlayRamC7FC,y
    dey
    bne @at0
    lda OBJ_WORK_E,x
    clc
    adc OBJ_WORK_D,x
    sta OverlayRamC7FC
    rts

; @disc bytes OrbitByTrail101ELags 71:CC1B 16
; @original OrbitByTrail101E 71:CBE5
; WHAT IT DOES: Runs $CC2B, then out at the angle the trail holds at this piece's lag; slot $10's OBJ_WORK_M counts the state on.
; HOW: The calls in turn. The speed word zTemp00-01 (OBJ_WORK_I * 256) is one 16-bit store.
; Entry: X object. Exit: as the last call, compare or load left them.
OrbitByTrail101E:
.a8
.i8
    CALL FollowPreviousWithSlot16_101E
    ldy OBJ_WORK_D,x
    lda OrbitByTrail101ELags,y
    tay
    lda OBJ_WORK_I,x
    xba
    lda #$00
    rep #$20
    .a16
    sta <zTemp00
    sep #$20
    .a8
    lda OverlayRamC7FC,y
    sta OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_M+16
    beq @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original TouchThenTurn117B 70:B300
; WHAT IT DOES: Calls $AA35 with the point $1C,$1A, taking the push off again; on contact with slot 0 rising or falling, faces the player and goes on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
TouchThenTurn117B:
.a8
.i8
    lda #$83
    sta OBJ_SPRITE_ATTR,x
    lda #$1C
    sta <zTemp08
    lda #$1A
    sta <zTemp09
    CALL ContactWithPlayer
    php
    lda <zPlayerPush
    and #$F9
    sta <zPlayerPush
    plp
    bcc @at0
    lda OBJ_VY+1
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_WORK_E,x
    lda #$05
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; @original PatrolList0_117E 71:CA5C
; WHAT IT DOES: Runs $CA7C with A 0 and $CAEF facing as OBJ_WORK_H says; every $B0 counts that way turns round.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
PatrolList0_117E:
.a8
.i8
    lda #$00
    CALL ListByAThenCheck117E
    CALL State4Or7ByPlayerNear117E
    lda OBJ_WORK_H,x
    sta OBJ_FACING_LEFT,x
    dec OBJ_WORK_E,x
    bne @at0
    lda #$B0
    sta OBJ_WORK_E,x
    lda OBJ_WORK_H,x
    eor #$01
    sta OBJ_WORK_H,x
@at0:
    rts

; @original PatrolList3_117E 71:CB1F
; WHAT IT DOES: Runs $CA7C with A 3 and $CAEF facing as OBJ_WORK_H says; every $B0 counts that way turns round.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
PatrolList3_117E:
.a8
.i8
    lda #$03
    CALL ListByAThenCheck117E
    CALL State4Or7ByPlayerNear117E
    lda OBJ_WORK_H,x
    sta OBJ_FACING_LEFT,x
    dec OBJ_WORK_E,x
    bne @at0
    lda #$B0
    sta OBJ_WORK_E,x
    lda OBJ_WORK_H,x
    eor #$01
    sta OBJ_WORK_H,x
@at0:
    rts

; @original TurnToAttack117E 71:CC25
; WHAT IT DOES: Runs $CA7C with A 2, keeps the facing in OBJ_WORK_H, runs $CC46; with the player at least $48 across, state 3.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
TurnToAttack117E:
.a8
.i8
    lda #$02
    CALL ListByAThenCheck117E
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_H,x
    CALL State8WhenWorkFEnds117E
    CALL VecDistanceXToPlayer
    cmp #$48
    bcc @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original LeadTrail12DC 70:BA1F
; WHAT IT DOES: Counts OBJ_WORK_H, runs three of the overlay's steps, moves the $F0-byte trail at $BA41 along one and puts OBJ_WORK_E plus OBJ_WORK_D at its head.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LeadTrail12DC:
.a8
.i8
    inc OBJ_WORK_H,x
    CALL ParryWhenHit12DC
    CALL HitStopToState6_12DC
    CALL JumpByStateTable12DC388
    ldy #$EF
@at0:
    lda OverlayRamBA41-1,y
    sta OverlayRamBA41,y
    dey
    bne @at0
    lda OBJ_WORK_E,x
    clc
    adc OBJ_WORK_D,x
    sta OverlayRamBA41
    rts

; @original LandThenHittable12DC 70:BBDC
; WHAT IT DOES: Runs $BCA8; every fourth count of OBJ_WORK_H runs $BBF4, and carry from it makes the object hittable.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LandThenHittable12DC:
.a8
.i8
    CALL WaveAccumulate12DC
    lda OBJ_WORK_H,x
    and #$03
    bne @at0
    CALL FallToFloorA4_12DC
    bcc @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @disc load stage 12
; @disc bytes List12DC_BFA9 70:BFA9 13
; @original FallListThenWait12DC 70:BF90
; WHAT IT DOES: Runs $BBF4 and the list at $BFA9; at its end a wait of $40, substate on.
; HOW: The list pointer is one 16-bit store. The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
FallListThenWait12DC:
.a8
.i8
    CALL FallToFloorA4_12DC
    rep #$20
    .a16
    lda #.loword(List12DC_BFA9)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$40
    sta OBJ_WORK_L,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc code AnimateByWorkDThenState12DEStates 71:C8A3 5 pick=C8AD:LoadByArg12DE,C922:TurnQuarterAlt12DE,C95A:DriftThenPickBySide12DE,C973:HomeOnAngle12DE,C9A3:MoveYThenClearOffScreen12DE
; @disc ptrs AnimateByWorkDThenState12DELists 71:C9B9 4
; @disc bytes List12DE_C9C1 71:C9C1 9
; @disc bytes List12DE_C9CA 71:C9CA 9
; @disc bytes List12DE_C9D3 71:C9D3 9
; @disc bytes List12DE_C9DC 71:C9DC 9
; @original AnimateByWorkDThenState12DE 71:C878
; WHAT IT DOES: Runs the frame list bits 4-6 of OBJ_WORK_D halved pick, then the state's handler.
; HOW: The list pointer and the handler's address are one 16-bit copy each (the handler's A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the last call, compare or load left them.
AnimateByWorkDThenState12DE:
.a8
.i8
    lda OBJ_WORK_D,x
    and #$70
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    rep #$20
    .a16
    lda AnimateByWorkDThenState12DELists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda AnimateByWorkDThenState12DEStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original LandThenHittable12DE 71:CADF
; WHAT IT DOES: Every fourth count of OBJ_WORK_D runs $CAF4; carry from it makes the object hittable, state on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LandThenHittable12DE:
.a8
.i8
    lda OBJ_WORK_D,x
    and #$03
    bne @at0
    CALL FallToFloor93_12DE
    bcc @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @disc bytes List12DE_CE19 71:CE19 17
; @original FallListThenWait12DE 71:CE00
; WHAT IT DOES: Runs $CAF4 and the list at $CE19; at its end a wait of $80, substate on.
; HOW: The list pointer is one 16-bit store. The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
FallListThenWait12DE:
.a8
.i8
    CALL FallToFloor93_12DE
    rep #$20
    .a16
    lda #.loword(List12DE_CE19)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$80
    sta OBJ_WORK_G,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc load stage 14
; @disc bytes AnimateThenLeapAcross161CSpeeds 70:B97B 2
; @original AnimateThenLeapAcross161C 70:B94C
; WHAT IT DOES: At the end of the list leaps toward the farther half of the screen, substate on.
; HOW: OBJ_X's low byte alone is rotated (byte data); OBJ_VX = speed * 256 and OBJ_VY = $FD00 are each one 16-bit store (the speed built in B with xba); the slot doubled once in Y.
; Entry: X object. Exit: as the last call, compare or load left them.
AnimateThenLeapAcross161C:
.a8
.i8
    ldy #$04
    CALL FaceAndAnimate161C
    bne @at0
    txa
    asl a
    tay
    lda OBJ_X,y
    rol a
    rol a
    and #$01
    eor #$01
    sta <zBurstCount
    ldy <zBurstCount
    lda AnimateThenLeapAcross161CSpeeds,y
    xba
    txa
    asl a
    tay
    lda #$00
    rep #$20
    .a16
    sta OBJ_VX,y
    lda #$FD00
    sta OBJ_VY,y
    sep #$20
    .a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc load stage 16
; @disc bytes ChannelByFrame18DBChannels 70:B175 14
; @original ChannelByFrame18DB 70:B153
; WHAT IT DOES: Counts OBJ_WORK_D, runs $B183 and $B1AE; while OBJ_WORK_J is 0, a frame from $52 on starts its list channel in slot 4.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ChannelByFrame18DB:
.a8
.i8
    inc OBJ_WORK_D,x
    CALL HitInStates5To7_18DB
    CALL JumpByStateTable18DB1AE
    lda OBJ_WORK_J,x
    bne @at0
    lda OBJ_FRAME,x
    sec
    sbc #$52
    bcc @at0
    tay
    lda ChannelByFrame18DBChannels,y
    phx
    ldx #$04
    CALL VecStartListChannelKind2
    plx
@at0:
    rts

; @disc code FaceThenSubstate18DBSubstates 70:B2B6 7 pick=B2D5:FaceThenSubstate18DBSubstatesEntryB2D5,B2DE:CountThenDrop26_18DB,B30D:StartWhenSlot18Step7_18DB,B327:CountThenSound91_18DB,B34E:ListSpitThenStart18DB,B3E8:RestartWithSlot18Step7_18DB,B3F9:ListWithChecksThenSpawn18DB
; @original FaceThenSubstate18DB 70:B296
; WHAT IT DOES: Faces the player and runs $B2C4; unless that sets carry, the substate's handler.
; HOW: The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the last call, compare or load left them.
FaceThenSubstate18DB:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    CALL CountStateWhenHit18DB
    bcc @at0
    rts
@at0:
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda FaceThenSubstate18DBSubstates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original FaceThenSubstate18DBSubstatesEntryB2D5 70:B2D5
; WHAT IT DOES: A handler of FaceThenSubstate18DBSubstates that the disassembly has no routine of its own for (the code at 70:B2D5, decoded from the disc image).
; HOW: Decoded from the disc image: the instructions of the original, one for one.
; Entry: X object. Exit: as the last instruction left them.
FaceThenSubstate18DBSubstatesEntryB2D5:
.a8
.i8
    lda #$40
    sta OBJ_PAD_FORCE_FRAMES,x
    inc OBJ_SUBSTATE,x
    rts

