; The enemy routines of asm/rondo/object/enemies_stage0a_temp.s converted for the SA-1: object routines of the stage overlays whose enemy kinds the
; original lists together. Conventions: snes/game/player_input.s's head; macros: huc.inc, slot.inc.
;
; The tables and animation lists the routines read are the disc's own, as the overlay held them, declared by @disc lines (the lists
; the routines hand to StepObjectFrames in zTemp10-11 are local tables of this file: the callee reads them in the data bank it was called
; with). The words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit (rep #$20 runs, the slot doubled in an index register).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export BounceAtWalls, FaceBreakAndRun, BreakWhenHit
.export JumpByStateTableC, StartWithPartner, StopWhenLanded
.export WalkAndAttackA, WalkByPhase, SlowToPlayer
.export BounceWithHeight4, ChooseAttackByDistance, WalkAndAttackB
.export ChasePlayerA, ChasePlayerB, ChooseNextMove
.export StepAndLunge, WalkThenTurn, TurnWhenWaitEnds
.export StepAndShout, StepWithArmor, StepAndPounce
.export FlashAndCount, ShootArrow, FollowPartner
.export HopAndSettle, SetHitboxByFrame, StartKnifeThrower
.export CountBothWaits, CountDownThenAdvance, CountDownAngleThenAdvance


.segment "CODE"
.a8
.i8

; The animation lists and records the routines point at (listed before the other tables: a pointer takes the first table that holds it).
; @disc load stage 6
; @disc bytes AnimList_LC260 71:C260 9
; @disc bytes AnimList_LC347 71:C347 31
; @disc bytes AnimList_LC3C5 71:C3C5 21
; @disc bytes AnimList_LC401 71:C401 15
; @disc bytes WalkByPhaseSteps_LC0FD 71:C0FD 7
; @disc bytes WalkByPhaseSteps_LC104 71:C104 5
; @disc bytes WalkByPhaseSteps_LC109 71:C109 5
; @disc bytes WalkByPhaseSteps_LC10E 71:C10E 5
; @disc bytes StepAndShoutLists_LC301 71:C301 29
; @disc bytes StepAndShoutLists_LC2E8 71:C2E8 25

; @original BounceAtWalls 70:AB3A
; WHAT IT DOES: Moves the object along X and asks the floor (request 9); when the floor under the side it is moving to has no wall bit, or the wall
; ahead (request 2) has none, it goes on; otherwise it turns round (NegateVelocityX) and moves once more.
; HOW: ApplyVelocityX, ProbeTerrain twice, NegateVelocityX; the answer is C: set when it turned. No 16-bit quantity: the speed's sign is read from its high byte alone (the slot doubled in Y, which the original's TAY then overwrites as well).
; Entry: X object, Y the probe's column. Exit: C set when the object turned round; A and the flags as the last instructions left them.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are handled 16-bit where the original uses them as words (X and Y kept).
BounceAtWalls:
    .a8
    .i8
    CALL VecApplyVelocityX
    lda #$09
    CALL VecProbeTerrain
    txa
    asl a
    tay
    lda OBJ_VX+1,y              ; the speed's sign: its high byte alone (byte data)
    rol a
    rol a
    and #$01
    eor #$01
    tay
    lda TileHit+1,y
    and #$01
    beq @at0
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
    clc
    rts
@at0:
    CALL VecNegateVelocityX
    CALL VecApplyVelocityX
    sec
    rts

; @original FaceBreakAndRun 70:BFF2
; WHAT IT DOES: One frame of the cave object: its life timer goes up, it faces the player in some states (FaceThePlayerInSomeStatesD), may break (BreakWhenHit) and then the code its state names runs.
; HOW: INC, two calls, a tail jump through the state table (JumpByStateTableC).
; Entry: X object. Exit: as the code jumped to.
FaceBreakAndRun:
    .a8
    .i8
    inc OBJ_WORK_D,x
    CALL FaceThePlayerInSomeStatesD
    jsr BreakWhenHit
    jmp JumpByStateTableC

; @original BreakWhenHit 71:C01F
; WHAT IT DOES: An object in a state below $0B whose status bit 7 is set clears the object after it, stops its hitbox and animation,
; sets OBJ_WORK_L to $40 and enters state $0B.
; HOW: Reads the state and the status flags; ClearObject on slot plus one.
; Entry: X object. Exit: A $0B, N and Z from it, C 0.
BreakWhenHit:
    .a8
    .i8
    lda OBJ_STATE,x
    cmp #$0B
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    inx
    CALL VecClearObject
    dex
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$40
    sta OBJ_WORK_L,x
    lda #$0B
    sta OBJ_STATE,x
@at0:
    rts

; @original JumpByStateTableC 71:C046
; WHAT IT DOES: Goes to the code a table at $C058 names for the object's state.
; HOW: The table's word goes to zTemp00-01 (one 16-bit copy; A is then reloaded as the high byte, so A, N and Z are the original's; C untouched) and the code is jumped through it.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
; SNES: its tables are read from the disc into this file (@disc); the jump goes through a table of this file's routines (near stubs for other files').
; @disc load stage 6
; @disc code JumpByStateTableCHandlers 71:C058 12 pick=C070:StartWithPartner,C088:StopWhenLanded,C0A0:WalkAndAttackA,C163:WalkAndAttackB,C184:ChasePlayerA,C1B1:ChasePlayerB,C22A:StepAndLunge,C269:WalkThenTurn,C2A2:StepAndShout,C31E:StepWithArmor,C366:StepAndPounce,C3DA:FlashAndCount
JumpByStateTableC:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda JumpByStateTableCHandlers,y
    sta <zTemp00                ; the handler's address, one word (a pointer in zero page)
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original StartWithPartner 71:C070
; WHAT IT DOES: Loads the object's record, sets OBJ_WORK_E to $B0 and its angle byte to $40, and starts a kind $25 object at its place in the slot
; after it.
; HOW: LoadObjectRecord, ClearObjectInY, a tail jump into StartObjectAtPlace.
; Entry: X object. Exit: A the last byte copied, Y the slot plus one, C from the record.
StartWithPartner:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$B0
    sta OBJ_WORK_E,x
    lda #$40
    sta OBJ_WORK_F,x
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$25
    JUMP VecStartObjectAtPlace

; @original StopWhenLanded 71:C088
; WHAT IT DOES: Unless slot $54's frame is 4, asks StopOnLanding with a probe height of 4; on landing the object's animation is reset and it enters
; its next state.
; HOW: StopOnLanding, two stores, an INC.
; Untraced: one byte.
; Entry: X object, Y the probe's column, C passed on. Exit: the mover's registers, then N and Z of the new state when landed.
StopWhenLanded:
    .a8
    .i8
    lda OBJ_FRAME+84
    cmp #$04
    beq @at0
    lda #$04
    CALL VecStopOnLanding
    bcc @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @original WalkAndAttackA 71:C0A0
; WHAT IT DOES: WalkByPhase 0 and ChooseAttackByDistance; the object faces its walking direction, counts OBJ_WORK_E down and at zero resets it to $B0
; and turns the direction round.
; HOW: attack_walk with phase 0.
; Entry: X object, Y the probe's column. Exit: see attack_walk_exit_shim.
WalkAndAttackA:
    .a8
    .i8
    lda #$00
    jsr WalkByPhase
    jsr ChooseAttackByDistance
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

; @original WalkByPhase 71:C0C0
; WHAT IT DOES: A walking step for the phase in A (0 to 3): the phase times four picks an animation list pointer and a speed word from the table at $C0ED;
; the list is stepped; when a new frame comes the object slows toward the player (SlowToPlayer), turns its speed round when its direction byte OBJ_WORK_H says,
; and moves with BounceWithHeight4.
; HOW: StepObjectFrames, SlowToPlayer, NegateVelocityX, BounceWithHeight4. 16-bit: the list pointer (zTemp10-11) and OBJ_VX are word copies from the table row (the slot doubled in X, X pushed and pulled; Y kept).
; Entry: X object, A the phase, Y the probe's column. Exit: the step's flags when no new frame; else as BounceAtWalls.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are handled 16-bit where the original uses them as words (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 6
; @disc bytes WalkByPhaseSteps 71:C0ED 16 fmt=pw
WalkByPhase:
    .a8
    .i8
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda WalkByPhaseSteps,y
    sta <zTemp10                ; the animation list pointer
    lda WalkByPhaseSteps+2,y
    sta OBJ_VX,x                ; the speed word
    sep #$20
    .a8
    plx
    CALL VecStepObjectFrames
    bcc @at0
    jsr SlowToPlayer
    lda OBJ_WORK_H,x
    beq @at1
    CALL VecNegateVelocityX
@at1:
    jsr BounceWithHeight4
@at0:
    rts

; @original SlowToPlayer 71:C113
; WHAT IT DOES: When the player is within 5 along X, the object's X speed becomes that distance and its direction byte OBJ_WORK_H the
; side the player is on (inverted).
; HOW: DistanceXToPlayer, SideOfPlayer. 16-bit: OBJ_VX is one word store (the distance in the high byte, the low byte 0; the slot doubled in X, X pushed and pulled; Y kept); A at that point is reloaded by SideOfPlayer, as the original.
; Entry: X object. Exit: the compare with 5, or A the flipped side bit.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are handled 16-bit where the original uses them as words (X and Y kept).
SlowToPlayer:
    .a8
    .i8
    CALL VecDistanceXToPlayer
    cmp #$05
    bcs @at0
    phx
    pha
    txa
    asl a
    tax
    pla
    rep #$20
    .a16
    and #$00FF
    xba
    sta OBJ_VX,x                ; the speed word: the distance as the high byte, low byte 0
    sep #$20
    .a8
    plx
    CALL VecSideOfPlayer
    and #$01
    eor #$01
    sta OBJ_WORK_H,x
@at0:
    rts

; @original BounceWithHeight4 71:C12B
; WHAT IT DOES: BounceAtWalls with a probe height of 4.
; HOW: A store into zProduct1, then the call.
; Entry: X object, Y the probe's column. Exit: as BounceAtWalls.
BounceWithHeight4:
    .a8
    .i8
    lda #$04
    sta <SpriteFlipMask
    jsr BounceAtWalls
    rts

; @original ChooseAttackByDistance 71:C133
; WHAT IT DOES: When the player is within $20 vertically the object resets its animation, sets OBJ_WORK_K 1 and enters state 4; else when within
; $18 along X it resets, sets OBJ_WORK_K 2 and enters state 7.
; HOW: DistanceYToPlayer, DistanceXToPlayer.
; Entry: X object. Exit: the last compare or load.
ChooseAttackByDistance:
    .a8
    .i8
    CALL VecDistanceYToPlayer
    cmp #$20
    bcs @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$01
    sta OBJ_WORK_K,x
    lda #$04
    sta OBJ_STATE,x
    rts
@at0:
    CALL VecDistanceXToPlayer
    cmp #$18
    bcs @at1
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$02
    sta OBJ_WORK_K,x
    lda #$07
    sta OBJ_STATE,x
@at1:
    rts

; @original WalkAndAttackB 71:C163
; WHAT IT DOES: As WalkAndAttackA with phase 3.
; HOW: attack_walk with phase 3.
; Entry and exit: as WalkAndAttackA.
WalkAndAttackB:
    .a8
    .i8
    lda #$03
    jsr WalkByPhase
    jsr ChooseAttackByDistance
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

; @original ChasePlayerA 71:C184
; WHAT IT DOES: Enters state 5 when the player is within $64 along X, walks (phase 1), takes its facing as its direction, chooses its next move, and goes to state 3
; when the player is $40 or more away vertically.
; HOW: DistanceXToPlayer, WalkByPhase, ChooseNextMove, DistanceYToPlayer.
; Entry: X object, Y the probe's column, C passed on. Exit: see chase_exit_shim.
ChasePlayerA:
    .a8
    .i8
    CALL VecDistanceXToPlayer
    cmp #$64
    bcs @at0
    lda #$05
    sta OBJ_STATE,x
@at0:
    lda #$01
    jsr WalkByPhase
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_H,x
    jsr ChooseNextMove
ChasePlayerA_testY:
    CALL VecDistanceYToPlayer
    cmp #$40
    bcc @at1
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
@at1:
    rts

; @original ChasePlayerB 71:C1B1
; WHAT IT DOES: As ChasePlayerA, but it enters state 4 when the player is $78 or more away along X and its direction is its facing turned round.
; HOW: As ChasePlayerA.
; Entry and exit: as ChasePlayerA.
ChasePlayerB:
    .a8
    .i8
    CALL VecDistanceXToPlayer
    cmp #$78
    bcc @at0
    lda #$04
    sta OBJ_STATE,x
@at0:
    lda #$01
    jsr WalkByPhase
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_H,x
    jsr ChooseNextMove
    bra ChasePlayerA_testY

; @original ChooseNextMove 71:C1CF
; WHAT IT DOES: While the object in slot 0 is in OBJ_SUBSTATE state 1 and the player is $50 or more away along X and the distance sum is even, the
; object resets its animation and enters state 9; otherwise its wait OBJ_WORK_F counts down and at zero it resets, picks a new wait from the table
; at $C226 by the distance sum and its next state from the table at $C223 by a counter OBJ_WORK_M, which goes up one.
; HOW: DistanceXToPlayer, PlayerDistanceSum (twice, with the carry the compares left), table reads (bank 71).
; Entry: X object, C entry (it reaches PlayerDistanceSum when a compare did not set it). Exit: the last compare, AND, DEC or INC.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 6
; @disc bytes ChooseNextMoveOrder 71:C21B 15
; @disc bytes ChooseNextMoveStates 71:C223 7
; @disc bytes ChooseNextMoveWaits 71:C226 4
ChooseNextMove:
    .a8
    .i8
    lda OBJ_SUBSTATE
    cmp #$01
    bne @at0
    CALL VecDistanceXToPlayer
    cmp #$50
    bcc @at0
    CALL VecPlayerDistanceSum
    and #$01
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$09
    sta OBJ_STATE,x
    rts
@at0:
    dec OBJ_WORK_F,x
    bne @at1
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    CALL VecPlayerDistanceSum
    and #$03
    tay
    lda ChooseNextMoveWaits,y
    sta OBJ_WORK_F,x
    lda OBJ_WORK_M,x
    and #$07
    tay
    lda ChooseNextMoveOrder,y
    tay
    lda ChooseNextMoveStates,y
    sta OBJ_STATE,x
    inc OBJ_WORK_M,x
@at1:
    rts

; @original StepAndLunge 71:C22A
; WHAT IT DOES: Steps the animation list at $C260; when it ends the object resets its animation and enters state 4; on the new frame 7 it plays sound $1F
; (on the first screen), takes an X speed from a table at $C25E by its facing and moves with BounceWithHeight4.
; HOW: StepObjectFrames, SoundIfOnFirstScreen, BounceWithHeight4. 16-bit: the list pointer is one word store; the lunge speed is set by its high byte alone (a byte store, the slot doubled in X, X pushed and pulled; Y kept).
; Entry: X object, Y kept unless a callee sets it. Exit: see the wrapper.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are handled 16-bit where the original uses them as words (X and Y kept); the list handed to StepObjectFrames in zTemp10-11 is a table of this file; its tables are read from the disc into this file (@disc).
; @disc load stage 6
; @disc bytes StepAndLungeSpeeds 71:C25E 11
StepAndLunge:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_LC260)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$07
    bne @at1
    lda #$1F
    CALL VecSoundIfOnFirstScreen
    ldy OBJ_FACING_LEFT,x
    lda StepAndLungeSpeeds,y
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX+1,x              ; the high byte alone (byte data); Y kept as the original
    plx
    jsr BounceWithHeight4
@at1:
    rts
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
    rts

; @original WalkThenTurn 71:C269
; WHAT IT DOES: Walks by phase 2, takes its facing as its direction, runs TurnWhenWaitEnds, and when the player is $48 or more away along X resets its
; animation and enters state 3.
; HOW: WalkByPhase, TurnWhenWaitEnds, DistanceXToPlayer.
; Entry: X object, Y the probe's column. Exit: the walk's, then the last compare or load.
WalkThenTurn:
    .a8
    .i8
    lda #$02
    jsr WalkByPhase
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_H,x
    jsr TurnWhenWaitEnds
    CALL VecDistanceXToPlayer
    cmp #$48
    bcc @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original TurnWhenWaitEnds 71:C28A
; WHAT IT DOES: Counts the angle byte down; at zero resets the animation, takes OBJ_WORK_I from the player's side (bit 1, vertical) and enters state 8.
; HOW: DEC, SideOfPlayer and a shift.
; Entry: X object. Exit: wait running: N and Z from the count; at zero A $08, C bit 0 of the sides.
TurnWhenWaitEnds:
    .a8
    .i8
    dec OBJ_WORK_F,x
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    CALL VecSideOfPlayer
    lsr a
    sta OBJ_WORK_I,x
    lda #$08
    sta OBJ_STATE,x
@at0:
    rts

; @original StepAndShout 71:C2A2
; WHAT IT DOES: Steps the animation list a table at $C2E4 names for OBJ_WORK_I; when the list ends it resets, enters state 7 and picks a wait
; from the table at $C2E0 by the distance sum; on a new frame $26 or $2D it plays sound $1F if the object is on the first screen.
; HOW: StepObjectFrames, PlayerDistanceSum, a tail jump into SoundIfOnFirstScreen. 16-bit: the list pointer is one word copy from the table.
; Entry: X object, Y kept unless a callee sets it. Exit: see the wrapper.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 6
; @disc bytes StepAndShoutWaits 71:C2E0 62
; @disc ptrs StepAndShoutLists 71:C2E4 2
StepAndShout:
    .a8
    .i8
    lda OBJ_WORK_I,x
    asl a
    tay
    rep #$20
    .a16
    lda StepAndShoutLists,y
    sta <zTemp10                ; the animation list pointer, one word
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$26
    beq @at2
    cmp #$2D
    bne @at1
@at2:
    lda #$1F
    JUMP VecSoundIfOnFirstScreen
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$07
    sta OBJ_STATE,x
    CALL VecPlayerDistanceSum
    and #$03
    tay
    lda StepAndShoutWaits,y
    sta OBJ_WORK_F,x
@at1:
    rts

; @original StepWithArmor 71:C31E
; WHAT IT DOES: Sets bits 0 and 1 of the object's OBJ_PACE while it steps the animation list at $C347; when the list ends it clears them, resets
; the animation and enters state 5.
; HOW: StepObjectFrames. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object, Y kept unless the step sets it. Exit: as the step; at the end A 5.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepWithArmor:
    .a8
    .i8
    lda OBJ_PACE,x
    ora #$03
    sta OBJ_PACE,x
    rep #$20
    .a16
    lda #.loword(AnimList_LC347)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda OBJ_PACE,x
    and #$FC
    sta OBJ_PACE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
@at0:
    rts

; @original StepAndPounce 71:C366
; WHAT IT DOES: Sets OBJ_3359 3 and steps the animation list at $C3C5; when it ends OBJ_3359 becomes 2, the animation resets and the object enters state 4; on
; the new frame $0E it plays sound $1A; on frames $0C and $0D it takes an X speed from a table at $C3BD by the frame and its facing and moves with
; BounceWithHeight4.
; HOW: StepObjectFrames, SoundIfOnFirstScreen, BounceWithHeight4. 16-bit: the list pointer is one word store; OBJ_VX is one word copy from the speed table (the slot doubled in X, X pushed and pulled; Y kept).
; Entry: X object, Y kept unless a callee sets it. Exit: see the wrapper.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are handled 16-bit where the original uses them as words (X and Y kept); the list handed to StepObjectFrames in zTemp10-11 is a table of this file; its tables are read from the disc into this file (@disc).
; @disc load stage 6
; @disc bytes StepAndPounceSpeeds 71:C3BD 29
StepAndPounce:
    .a8
    .i8
    lda #$03
    sta OBJ_WORK_C+1,x
    rep #$20
    .a16
    lda #.loword(AnimList_LC3C5)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$0E
    bne @at2
    lda #$1A
    CALL VecSoundIfOnFirstScreen
@at2:
    lda OBJ_FRAME,x
    sec
    sbc #$0C
    cmp #$02
    bcs @at1
    asl a
    asl a
    sta <zTemp00
    lda OBJ_FACING_LEFT,x
    asl a
    clc
    adc <zTemp00
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StepAndPounceSpeeds,y
    sta OBJ_VX,x                ; the speed word from the table
    sep #$20
    .a8
    plx
    jsr BounceWithHeight4
@at1:
    rts
@at0:
    lda #$02
    sta OBJ_WORK_C+1,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
    rts

; @original FlashAndCount 71:C3DA
; WHAT IT DOES: Flashes the object ($8A), steps the animation list at $C401, counts OBJ_WORK_L down and clears the object at zero; while it runs, when
; the count equals one of eight cue values (table at $C43B) it shoots an arrow with that cue's index.
; HOW: StepObjectFrames, DEC, a scan of the table, ShootArrow (reached by a branch). 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object, Y kept unless the step sets it. Exit: see the wrapper.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file; its tables are read from the disc into this file (@disc).
; @disc load stage 6
; @disc bytes FlashAndCountCues 71:C43B 24
FlashAndCount:
    .a8
    .i8
    lda #$8A
    sta OBJ_SPRITE_ATTR,x
    rep #$20
    .a16
    lda #.loword(AnimList_LC401)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_L,x
    bne @at0
    JUMP VecClearObject
@at0:
    CLY_KEEP
@at1:
    lda OBJ_WORK_L,x
    cmp FlashAndCountCues,y
    beq ShootArrow
    iny
    cpy #$08
    bcc @at1
    rts

; @original ShootArrow 71:C410
; WHAT IT DOES: Starts a kind $9C object at this object's place in the first free slot from $30, plays sound $15 if it is on the first screen,
; gives the new object an X and Y speed from a table at $C443 (two bytes by the cue's index doubled) and moves it once.
; HOW: The slot and the index are kept in zRichterObject and zHitSlot; FindFreeSlotFrom30, StartObjectAtPlace, SoundIfOnFirstScreen, ApplyVelocity. No 16-bit quantity: the new object's speeds are set by their high bytes alone (byte stores, its slot doubled in Y, Y pushed and pulled).
; Entry: X object, Y the cue's index. Exit: see the wrapper.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are handled 16-bit where the original uses them as words (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 6
; @disc bytes ShootArrowSpeeds 71:C443 16
ShootArrow:
    .a8
    .i8
    stx <zRichterObject
    sty <zHitSlot
    CALL VecFindFreeSlotFrom30
    bcc @done
    lda #$9C
    CALL VecStartObjectAtPlace
    lda #$15
    CALL VecSoundIfOnFirstScreen
    lda <zHitSlot
    asl a
    tax
    phy
    tya
    asl a
    tay
    lda ShootArrowSpeeds,x
    sta OBJ_VX+1,y              ; the speeds' high bytes alone (byte data)
    lda ShootArrowSpeeds+1,x
    sta OBJ_VY+1,y
    ply
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zRichterObject
@done:
    rts

; @original FollowPartner 71:C453
; WHAT IT DOES: In state 0 loads the object's record; later, when it has taken a hit of 2 or more it plays sound $12 and sets its timer to 5; it takes the place of the
; object before it, sets its hitbox from a four-byte row of the table at $C4AA by that object's frame less 1, copies its facing and hitbox flag, and is cleared
; if the object before it is not kind $24.
; HOW: LoadObjectRecord (a tail jump), SoundIfOnFirstScreen, CopyObjectPlaceBack, table reads (bank 71), ClearObject.
; Untraced: the clear (C4A6).
; Curated cases: tools/rondo/curated/follow_partner.txt (the traced arms with the partner of kind $24).
; Entry: X object, Y kept unless a callee sets it. Exit: see the wrapper.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 6
; @disc bytes FollowPartnerRows 71:C4AA 256
FollowPartner:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_HIT_TAKEN,x
    cmp #$02
    bcc @at1
    lda #$12
    CALL VecSoundIfOnFirstScreen
    lda #$05
    sta OBJ_INVULN_TIMER,x
@at1:
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    lda OBJ_FRAME-1,x
    sec
    sbc #$01
    asl a
    asl a
    tay
    lda FollowPartnerRows,y
    sta OBJ_HITBOX_DX,x
    lda FollowPartnerRows+1,y
    sta OBJ_HITBOX_DY,x
    lda FollowPartnerRows+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda FollowPartnerRows+3,y
    sta OBJ_HITBOX_HALF_H,x
    lda OBJ_FACING_LEFT-1,x
    sta OBJ_FACING_LEFT,x
    lda OBJ_HITBOX_ON-1,x
    sta OBJ_HITBOX_ON,x
    lda OBJ_KIND-1,x
    cmp #$24
    beq @at2
    JUMP VecClearObject
@at2:
    rts

; @original HopAndSettle 71:CCC3
; WHAT IT DOES: An object with a state and on the first screen row is lifted by sixteen times its next kind, moved by its Y speed, given gravity and asked for
; the floor (request 9, probe height 10): on floor its Y speed is stopped; then it is put back down by the same lift.
; HOW: Two 16-bit adds of the lift, ApplyVelocityY, ApplyGravity, ProbeTerrain. 16-bit: the position plus the lift (unsigned byte), OBJ_VY cleared, and the position less the lift are word operations (the slot doubled in X, X pushed and pulled; Y kept). The high byte test is a byte access. A and flags at exit: dead (the object loop reads none).
; Entry: X object, Y the probe's column, C passed to the lookup. Exit: see the wrapper.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are handled 16-bit where the original uses them as words (X and Y kept).
HopAndSettle:
    .a8
    .i8
    lda OBJ_STATE,x
    bne :+
    jmp @at0
:
    phx
    txa
    asl a
    tax
    lda OBJ_Y+1,x               ; the position's high byte alone (byte data)
    plx
    ora #$00                    ; N and Z from the byte again (PLX took them)
    beq :+
    jmp @at0
:
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda <zTemp00
    and #$00FF                  ; the lift, unsigned
    clc
    adc OBJ_Y,x
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocityY
    CALL VecApplyGravity
    lda #$0A
    sta <SpriteFlipMask
    lda #$09
    CALL VecProbeTerrain
    and #$01
    beq @at1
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
@at1:
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda <zTemp00
    and #$00FF
    eor #$FFFF
    sec
    adc OBJ_Y,x                 ; the position less the lift: one word subtract
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
@at0:
    rts

; @original SetHitboxByFrame 71:CD1B
; WHAT IT DOES: Turns the object's hitbox on and sets its X offset from a table at $CD39 by its frame less $80; from frame $86 on, the hitbox goes off and the
; offset 0.
; HOW: A compare of the frame and a table read (bank 71).
; Untraced: frames $86 and over (CD32).
; Entry: X object. Exit: frame under $86: A the table byte, Y the index, C and V from the subtract; else A the frame, the compare's flags.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 6
; @disc bytes SetHitboxByFrameDxs 71:CD39 6
SetHitboxByFrame:
    .a8
    .i8
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda OBJ_FRAME,x
    cmp #$86
    bcs @at0
    sec
    sbc #$80
    tay
    lda SetHitboxByFrameDxs,y
    sta OBJ_HITBOX_DX,x
    rts
@at0:
    stz OBJ_HITBOX_ON,x
    stz OBJ_HITBOX_DX,x
    rts

; @original StartKnifeThrower 71:CD3F
; WHAT IT DOES: Loads the object's record. If its next kind is a count (bit 7 clear) it starts that many kind $30 objects after it, each numbered from $81 up, each
; remembering this object's slot and its slot plus count; then the count loses bit 7, its low bit decides the facing, and the throw, the timers and the angle are
; picked (ThrowByNextKindB, PickTimersAtRandomB, PickAngleAtRandomB).
; HOW: LoadObjectRecord, a loop of ClearObjectInY and StartObjectAtPlace.
; Untraced: one byte.
; Entry: X object. Exit: see the wrapper (the three picks, one after the other).
StartKnifeThrower:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    bmi @at0
    txa
    sta OBJ_WORK_M,x
    clc
    adc OBJ_START_ARG,x
    sta OBJ_WORK_N,x
    txa
    tay
    iny
    lda #$81
    sta <zTemp00
@at1:
    CALL VecClearObjectInY
    lda #$30
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_START_ARG,y
    txa
    sta OBJ_WORK_M,y
    lda OBJ_WORK_N,x
    sta OBJ_WORK_N,y
    inc <zTemp00
    iny
    dec OBJ_START_ARG,x
    bne @at1
@at0:
    lda OBJ_START_ARG,x
    and #$7F
    sta OBJ_START_ARG,x
    and #$01
    eor #$01
    sta OBJ_FACING_LEFT,x
    CALL ThrowByNextKindB
    CALL PickTimersAtRandomB
    CALL PickAngleAtRandomB
    rts

; @original CountBothWaits 71:CDEE
; WHAT IT DOES: Runs both waits, CountDownThenAdvance and CountDownAngleThenAdvance.
; HOW: Two calls.
; Entry: X object. Exit: as the second.
CountBothWaits:
    .a8
    .i8
    jsr CountDownThenAdvance
    jsr CountDownAngleThenAdvance
    rts

; @original CountDownThenAdvance 71:CDF5
; WHAT IT DOES: A 16-bit wait (OBJ_WORK_E low, the life timer high): while it is not zero it counts down; at zero it picks new timers (PickTimersAtRandomB),
; stops the animation and enters state 2.
; HOW: An ORA of the two bytes, a 16-bit subtract.
; Untraced: the arm at zero (CDFD to CE0B).
; Entry: X object. Exit: see the wrapper.
CountDownThenAdvance:
    .a8
    .i8
    lda OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    bne @at0
    CALL PickTimersAtRandomB
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$02
    sta OBJ_STATE,x
    rts
@at0:
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
    rts

; @original CountDownAngleThenAdvance 71:CE1E
; WHAT IT DOES: With the object's X high byte 0, a 16-bit wait (OBJ_WORK_F high, OBJ_WORK_G low) counts down; at zero it picks a new angle
; (PickAngleAtRandomB), stops the animation, clears OBJ_SUBSTATE and enters state 3.
; HOW: An ORA of the two bytes, a 16-bit subtract. No 16-bit memory word here: the wait is OBJ_WORK_F (high) and OBJ_WORK_G (low), separate byte arrays, counted down in bytes; the position's high byte is tested alone (byte access).
; Entry: X object. Exit: see the wrapper.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are handled 16-bit where the original uses them as words (X and Y kept).
CountDownAngleThenAdvance:
    .a8
    .i8
    phx
    txa
    asl a
    tax
    lda OBJ_X+1,x               ; the position's high byte alone (byte data)
    plx
    ora #$00                    ; N and Z from the byte again (PLX took them)
    bne @at0
    lda OBJ_WORK_F,x
    ora OBJ_WORK_G,x
    bne @at1
    CALL PickAngleAtRandomB
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    lda #$03
    sta OBJ_STATE,x
    rts
@at1:
    lda OBJ_WORK_G,x
    sec
    sbc #$01
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    sbc #$00
    sta OBJ_WORK_F,x
@at0:
    rts

