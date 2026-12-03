; The objects' dispatch by kind: asm/rondo/object/object_dispatch.s's DispatchByKind0259 converted for the SA-1
; (the copy of the overlay at sector 0259, which Stage 0 runs). Conventions: snes/game/player_input.s's head.
;
; The original jumps, through zTemp00-01, to the address its kind table at $AB3A names. The port jumps through its
; own table of the same handlers (KindHandlerJump, each address less one, to RTS to) and leaves the original's
; address in zTemp00-01 too, from the disc's table (KindHandlers0259, tools/snes/logic/gamedata.py, which checks
; that its first 49 words are the ones this table is written for): those two bytes are state the proof compares.
; A kind is reduced as the original does it, (kind - 1) doubled in a byte, so kinds above $80 name the table's
; first 128 entries again ($9B and up, the kinds a dying object turns into, name the falling items').
;
; The handlers are code of other files, not converted: each is a pending name (snes/game/pending.d/batch3.inc).
; The entries of kinds 50 up are not code addresses in the original (the table's words there are the data that
; follows it): they go to the pending DispatchKindWithoutHandler, which stops the SA-1 if an object ever has one.
; Kinds 20-22 and 24 name an RTS ($ABA5, which gamedata.py checks): DispatchNoHandler.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export DispatchByKind0259, DispatchNoHandler
.export BitMaskFromIndex032A, BitMaskFromIndex044A, BitMaskFromIndex123B, BitMaskFromIndex12EA, BitMaskFromIndex143A, BitMaskFromIndex1A3B, BitMaskFromIndex1CFA
.export StepReleaseOnHit, StepFallingItem, HurtCheckThenJumpByState, EnterHurtStateOnHit
.export InitObjectFromRecord, ClearOnLanding, FallAndBounce, FallThenWait
.export FallUntilFloor, FallThenClear, JumpByKindTable, CollectHearts
.export CollectScoreItem, ChangeKindFromTable, RunObjectState, AnimateKind88
.export SetBlinkFlash, StartKindFromCharacter, SettleOnLanding, LandThenWait
.export LandThenClear, BitMaskFromIndex, StartThrownItem, DropOffScreen
.export StartScorePickup, FallThenState, ClearWhenCountEnds, DispatchByKind18D9

.import KindHandlers0259
.import StageObjectRemove, TilePieceObject025A, StageGateByState, JumpByStateTable051A190, ByState025AAEFC, LoadRecordPlaceByKind, LoadRecordThenStepListByKind, LoadRecordSinkThenStepListByKind, LoadRecordThenSinkByF3520, StateMachineWithSoundAndList, DriftRecordThenMoveWithJitter, BossFrameRoutines, FollowObject19ThenStepListByMode, SoundWhenHurtThenByStateBADE, JumpByStateTable025C51C, FlyInAndAnnounce025B, LoadRecordOrCapPlayerX, ScriptByWaveThenByStateBECE, StartAtX120OrApplyVelocity, LoadRecordFlashByNumberThenMoveOrClear, LoadRecordRandomLiftThenMoveOrClear, LoadRecordAtPlayerPlace
.import DispatchKindWithoutHandler

.segment "CODE"
.a8
.i8

; The other overlays' dispatch, and the object routines of the overlay at sector 0519/051A (every stage runs them): added with the
; rest of asm/rondo/object/object_dispatch.s. Their tables are read from the disc at build time.
; @disc load stage 0
; @disc bytes StepReleaseOnHitList 70:A365 5
; @disc bytes AnimateKind88List 70:A745 9
; @disc bytes StepFallingItemVyLos 70:A3B1 8
; @disc ptrs StepFallingItemLists 70:A3B9 4
; @disc bytes StepFallingItemListData 70:A3C1 136
; @disc bytes HurtCheckThenJumpByStateHandlers 70:A45E 12
; @disc rets HurtCheckThenJumpByStateJump 70:A45E 6
; @disc bytes JumpByKindTableHandlers 70:A56B 20
; @disc rets JumpByKindTableJump 70:A56B 10
; @disc bytes CollectHeartsField94s 70:A5B0 2
; @disc bytes CollectHeartsField94Adds 70:A5B2 2
; @disc bytes CollectScoreItemScoreAddLoAdds 70:A5EB 4
; @disc bytes ChangeKindFromTableField93s 70:A650 24
; @disc bytes ChangeKindFromTableKinds 70:A668 9 at=StartKindFromCharacterKinds:0
; @disc bytes ChangeKindFromTableVxLos 70:A671 4
; @disc bytes RunObjectStateHandlers 70:A71E 14
; @disc rets RunObjectStateJump 70:A71E 7
; @disc bytes StartKindFromCharacterWorkEs 70:A79E 32
; @disc bytes StartThrownItemVxLos 70:A95E 32 at=StartThrownItemVyLos:2
; @disc bytes StartThrownItemFrames 70:A97E 2
; @disc bytes StartScorePickupFrames 70:A9DC 5
; @disc bytes StartScorePickupTemp00s 70:A9E1 10
; @disc load stage 16
; @disc bytes KindHandlers18D9 70:AAD5 256

; @original DispatchByKind0259 70:A313
; WHAT IT DOES: Sends an object to the code its kind names: the table at $AB3A holds one address per kind, kind 1
; first. Kind 0 does nothing.
; HOW: The original's table word to zTemp00-01, the port's table (address less one) pushed and an RTS to it, with
; A the table's high byte and Y the table index as the original has them at its jump.
; Entry: X object. Exit: as the code jumped to; at the jump A the table's high byte, Y the table index, N and Z
; from A, C bit 7 of kind less 1. Kind 0: A 0, Z set.
DispatchByKind0259:
    .a8
    .i8
    lda OBJ_KIND,x
    beq DispatchNoHandler
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda KindHandlers0259,y
    sta <zTemp00
    lda KindHandlerJump,y
    pha
    sep #$20
.a8
    lda <zTemp01
    rts
DispatchNoHandler:
    rts

; The handlers by (kind - 1), each one less than the address to jump to: the disc's table at $AB3A, 49 entries
; for the kinds 1-49, then the ones without a handler.
KindHandlerJump:
    .addr NEAR_StepReleaseOnHit-1, NEAR_StageObjectRemove-1, NEAR_HurtCheckThenJumpByState-1, NEAR_RunObjectState-1      ; kinds 1-4
    .addr NEAR_RunObjectState-1, NEAR_RunObjectState-1, NEAR_RunObjectState-1, NEAR_RunObjectState-1      ; kinds 5-8
    .addr NEAR_RunObjectState-1, NEAR_RunObjectState-1, NEAR_RunObjectState-1, NEAR_RunObjectState-1      ; kinds 9-12
    .addr NEAR_RunObjectState-1, NEAR_RunObjectState-1, NEAR_RunObjectState-1, NEAR_RunObjectState-1      ; kinds 13-16
    .addr NEAR_RunObjectState-1, NEAR_RunObjectState-1, NEAR_RunObjectState-1, DispatchNoHandler-1      ; kinds 17-20
    .addr DispatchNoHandler-1, DispatchNoHandler-1, NEAR_TilePieceObject025A-1, DispatchNoHandler-1      ; kinds 21-24
    .addr NEAR_StageGateByState-1, NEAR_StartThrownItem-1, NEAR_StepFallingItem-1, NEAR_StepFallingItem-1      ; kinds 25-28
    .addr NEAR_StepFallingItem-1, NEAR_StepFallingItem-1, NEAR_JumpByStateTable051A190-1, NEAR_ByState025AAEFC-1      ; kinds 29-32
    .addr NEAR_LoadRecordPlaceByKind-1, NEAR_LoadRecordThenStepListByKind-1, NEAR_LoadRecordSinkThenStepListByKind-1, NEAR_LoadRecordThenSinkByF3520-1      ; kinds 33-36
    .addr NEAR_StateMachineWithSoundAndList-1, NEAR_DriftRecordThenMoveWithJitter-1, NEAR_BossFrameRoutines-1, NEAR_FollowObject19ThenStepListByMode-1      ; kinds 37-40
    .addr NEAR_SoundWhenHurtThenByStateBADE-1, NEAR_JumpByStateTable025C51C-1, NEAR_FlyInAndAnnounce025B-1, NEAR_LoadRecordOrCapPlayerX-1      ; kinds 41-44
    .addr NEAR_ScriptByWaveThenByStateBECE-1, NEAR_StartAtX120OrApplyVelocity-1, NEAR_LoadRecordFlashByNumberThenMoveOrClear-1, NEAR_LoadRecordRandomLiftThenMoveOrClear-1      ; kinds 45-48
    .addr NEAR_LoadRecordAtPlayerPlace-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 49-52
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 53-56
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 57-60
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 61-64
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 65-68
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 69-72
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 73-76
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 77-80
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 81-84
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 85-88
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 89-92
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 93-96
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 97-100
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 101-104
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 105-108
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 109-112
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 113-116
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 117-120
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 121-124
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 125-128

; @original StepReleaseOnHit 70:A329
; WHAT IT DOES: An object that waits to be hit. It starts from its record; each frame after, it
; steps its animation list (the list at $A365); once it has taken a hit of 5 or more it records
; the event, takes its next kind and a timer of $10, goes back to state 0, and starts an object of
; kind $9B at its place in the first free slot from $50 to $53.
; Untraced: the arm where no slot from $50 to $53 is free (FindFreeSlotFrom50 ran in no script that far).
; HOW: LoadObjectRecord and a frame of 1 on state 0; else StepObjectFrames with the list's pointer
; put in zTemp10-11, then the hit byte compared with 5. The spawn is a tail jump into
; StartObjectAtPlace. The list is read from the disc's table at $A365 by the step (bank 70). 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object, Y kept unless a callee sets it. Exit: see the wrapper (started: A 1, C from
; the record; stepped: A the hit byte, C clear and N, Z from hit less 5; no slot: as
; FindFreeSlotFrom50; spawned: as StartObjectAtPlace with the slot found in Y).
StepReleaseOnHit:
    .a8
    .i8
    lda OBJ_STATE,x
    bne StepReleaseOnHit_at0
    CALL VecLoadObjectRecord
    lda #$01
    sta OBJ_FRAME,x
    rts
StepReleaseOnHit_at0:
    rep #$20
    .a16
    lda #.loword(StepReleaseOnHitList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc StepReleaseOnHit_at1
    CALL VecRecordObjectEvent
    lda OBJ_START_ARG,x
    sta OBJ_KIND,x
    lda #$10
    sta OBJ_INVULN_TIMER,x
    stz OBJ_STATE,x
    CALL VecFindFreeSlotFrom50
    bcc StepReleaseOnHit_at1
    lda #$9B
    JUMP VecStartObjectAtPlace
StepReleaseOnHit_at1:
    rts

; @original StepFallingItem 70:A36D
; WHAT IT DOES: A small thing that falls and then goes away. It starts from its record with its
; speed set from a two-byte row of the table at $A3B1 picked by its kind less $9B; each frame after,
; it moves down by its Y speed, clears its flash flag and steps the animation list the second table
; ($A3B9, by the same index) names; when the list ends the object is cleared.
; HOW: ApplyVelocityY, then StepObjectFrames with zTemp10-11 loaded from the table (bank 70); the clear is a tail jump into ClearObject, which leaves every register as it was. 16-bit: OBJ_VY is one word copy from the table (the slot doubled in X, X pushed and pulled; C kept by PHP / PLP, N and Z set again from A) and the list pointer is one word copy.
; Entry: X object, Y kept unless a callee sets it. Exit: see the wrapper (started: A the speed's low
; byte, Y the table index, C bit 7 of kind less $9B; else as StepObjectFrames).
StepFallingItem:
    .a8
    .i8
    lda OBJ_STATE,x
    bne StepFallingItem_at0
    CALL VecLoadObjectRecord
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_KIND,x
    sec
    sbc #$9B
    asl a
    tay
    php                         ; C (bit 7 of the kind less $9B) is an exit value
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StepFallingItemVyLos,y
    sta OBJ_VY,x                ; the Y speed, one word from the table
    sep #$20
    .a8
    plx
    plp
    ora #$00                    ; A the speed's low byte, N and Z from it, as the original
    rts
StepFallingItem_at0:
    CALL VecApplyVelocityY
    stz OBJ_SPRITE_ATTR,x
    lda OBJ_KIND,x
    sec
    sbc #$9B
    asl a
    tay
    rep #$20
    .a16
    lda StepFallingItemLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne StepFallingItem_at1
    JUMP VecClearObject
StepFallingItem_at1:
    rts

; @original HurtCheckThenJumpByState 70:A449
; WHAT IT DOES: Sends a hit object into its hurt state (EnterHurtStateOnHit), then goes to the code
; the table at $A45E names for the object's state.
; HOW: The hurt check, then the table's two bytes go to zTemp00-01 and the code is jumped through them. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object. Exit: as the code jumped to; A the table's high byte, N and Z from it, Y the
; doubled state, C the state's bit 7, X kept, V as on entry.
HurtCheckThenJumpByState:
    .a8
    .i8
    jsr EnterHurtStateOnHit
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda HurtCheckThenJumpByStateHandlers,y
    sta <zTemp00
    lda HurtCheckThenJumpByStateJump,y  ; the handler's address less one: the original jumps through zTemp00-01
    pha
    sep #$20
.a8
    lda <zTemp01
    rts

; @original EnterHurtStateOnHit 70:A46A
; WHAT IT DOES: Sends an object that is in one of its first four states and has taken a hit
; of 1 to 4 into state 5, the state its handler table uses for being hurt.
; HOW: Reads the state and the hit byte, each once, and writes the state only when both are
; from 1 to 4.
; Entry: X object. Exit: A and flags as the last compare or load left them; X and Y kept.
EnterHurtStateOnHit:
    .a8
    .i8
    lda OBJ_STATE,x
    beq EnterHurtStateOnHit_out
    cmp #$05
    bcs EnterHurtStateOnHit_out
    lda OBJ_HIT_TAKEN,x
    beq EnterHurtStateOnHit_out
    cmp #$05
    bcs EnterHurtStateOnHit_out
    lda #$05
    sta OBJ_STATE,x
EnterHurtStateOnHit_out:
    rts

; @original InitObjectFromRecord 70:A482
; WHAT IT DOES: Starts a newly placed object: loads its record, copies slot 0's byte of the
; OBJ_SPRITE_FLIP column into the object's, sets two of its counters and its animation delay to 4, and
; its timer to $60.
; HOW: Calls LoadObjectRecord through its vector (which keeps X), then stores each byte.
; Entry: X object. Exit: A $60, N and Z from it, C as LoadObjectRecord left it; Y 11; X kept. D clear.
InitObjectFromRecord:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda OBJ_SPRITE_FLIP
    sta OBJ_SPRITE_FLIP,x
    lda #$04
    sta OBJ_HITBOX_HALF_W,x
    sta OBJ_HITBOX_HALF_H,x
    lda #$04
    sta OBJ_WORK_E,x
    lda #$60
    sta OBJ_WORK_D,x
    rts

; @original ClearOnLanding 70:A49E
; WHAT IT DOES: One frame of an object that falls away: while it is not rising (its Y speed's top bit
; clear) it asks the floor with a probe height of 2 and, if the probe says floor, the object is cleared.
; Otherwise it takes its frame from OBJ_WORK_E and moves on one state.
; HOW: ProbeTerrain with the carry and column the caller left; the clear is a tail jump into ClearObject. 16-bit: the speed's sign is tested as the word's (N identical, Z not read); C, V and Y are kept across it (SLOT2F / YKEEP).
; Entry: X object, Y the probe's column, C passed to the lookup. Exit: cleared: as the probe left it,
; A 1; else A the frame, N and Z from the new state, C and V as the probe or entry left them.
ClearOnLanding:
    .a8
    .i8
    SLOT2F                      ; Y the slot doubled, every flag kept (C goes on to the probe)
    rep #$20
    .a16
    lda OBJ_VY,y                ; the speed's sign as the word's: N identical to the original's high-byte test
    sep #$20
    .a8
    YKEEP
    bmi ClearOnLanding_at0
    lda #$02
    sta <SpriteFlipMask
    lda #$01
    CALL VecProbeTerrain
    and #$01
    beq ClearOnLanding_at0
    JUMP VecClearObject
ClearOnLanding_at0:
    lda OBJ_WORK_E,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
    rts

; @original FallAndBounce 70:A4BD
; WHAT IT DOES: Moves an object by its velocity and asks the ground under it; on floor the
; object enters its next state. Unless the ground is deadly, the object's X speed is set
; from its angle (the full cosine) and its Y speed to $80, and its angle is turned on by
; $0280.
; HOW: Calls ApplyVelocity and ProbeTerrain (floor, height 0), then ScaleByCosine with a multiplier of 256; the angle is the two bytes OBJ_WORK_G (low) and OBJ_WORK_F (high), separate byte arrays, turned on by a byte chain. 16-bit: the multiplier (zTemp00-01), OBJ_VX from the product (zProduct1-2) and OBJ_VY are word stores (the slot doubled in Y, Y pushed and pulled).
; Entry: X object. Exit: A and flags from the last AND or add; X kept; Y as ScaleByCosine
; left it.
FallAndBounce:
    .a8
    .i8
    CALL VecApplyVelocity
    lda #$00
    sta <zProduct1
    lda #$01
    CALL VecProbeTerrain
    and #$01
    beq FallAndBounce_at0
    inc OBJ_STATE,x
FallAndBounce_at0:
    lda <zProduct0
    and #$10
    beq @r371
    jmp FallAndBounce_out
@r371:
FallAndBounce_bounce:
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00                ; the multiplier 256, one word
    sep #$20
    .a8
    lda OBJ_WORK_F,x
    CALL VecScaleByCosine
    SLOT2
    rep #$20
    .a16
    lda <zProduct1
    sta OBJ_VX,y                ; the X speed: the product's two bytes, one word
    lda #$0080
    sta OBJ_VY,y                ; the Y speed $0080
    sep #$20
    .a8
    YKEEP
    lda OBJ_WORK_G,x
    clc
    adc #$80
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    adc #$02
    sta OBJ_WORK_F,x
FallAndBounce_out:
    rts

; @original FallThenWait 70:A508
; WHAT IT DOES: A falling object's wait: it falls as FallUntilFloor does, and counts its life timer
; down; at zero the timer becomes $40 and the object moves on one state.
; HOW: FallUntilFloor, then DEC of the timer.
; Entry: X object, Y the probe's column, C passed on. Exit: see the wrapper (the fall's registers,
; then the timer's N and Z; at zero A $40 and N, Z from the new state).
FallThenWait:
    .a8
    .i8
    jsr FallUntilFloor
    dec OBJ_WORK_D,x
    bne FallThenWait_at0
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
FallThenWait_at0:
    rts

; @original FallUntilFloor 70:A519
; WHAT IT DOES: One frame of an object that drops until it finds floor. Only while the object is on
; the first screen down (its Y high byte 0) it asks the floor with a probe height of 0; deadly ground
; (bit 4) ends the frame by moving it down with ApplyVelocityY; when the probe does not report floor
; (bit 0) the object is moved on both axes and bounces off by its angle (the bounce the second half of
; FallAndBounce makes).
; HOW: ProbeTerrain with the carry and column the caller left. The deadly arm is a tail jump into ApplyVelocityY. No 16-bit quantity: the position's high byte is tested alone (the slot doubled in Y; C, V and Y kept, SLOT2F / YKEEP).
; Entry: X object, Y the probe's column, C passed to the lookup. Exit: see the wrapper.
FallUntilFloor:
    .a8
    .i8
    SLOT2F
    lda OBJ_Y+1,y               ; the position's high byte alone (byte data)
    YKEEP
    bne FallUntilFloor_at0
    lda #$00
    sta <SpriteFlipMask
    lda #$01
    CALL VecProbeTerrain
    and #$10
    beq FallUntilFloor_at1
    JUMP VecApplyVelocityY
FallUntilFloor_at1:
    lda <zProduct0
    and #$01
    bne FallUntilFloor_at0
    CALL VecApplyVelocity
    jmp FallAndBounce_bounce
FallUntilFloor_at0:
    rts

; @original FallThenClear 70:A53A
; WHAT IT DOES: A falling object that goes away: it falls as FallUntilFloor does and counts its life
; timer down; at zero the object is cleared. Until then its frame is 0, and it shows the frame in
; OBJ_WORK_E on the beats where bit 1 of the timer is set (a flicker).
; HOW: FallUntilFloor, DEC of the timer; the clear is a tail jump into ClearObject.
; Entry: X object, Y the probe's column, C passed on. Exit: see the wrapper.
FallThenClear:
    .a8
    .i8
    jsr FallUntilFloor
    dec OBJ_WORK_D,x
    bne FallThenClear_at0
    JUMP VecClearObject
FallThenClear_at0:
    stz OBJ_FRAME,x
    lda OBJ_WORK_D,x
    and #$02
    beq FallThenClear_at1
    lda OBJ_WORK_E,x
    sta OBJ_FRAME,x
FallThenClear_at1:
    rts

; @original JumpByKindTable 70:A556
; WHAT IT DOES: Goes to the code a table at $A56B names for the object's kind less $83 (the handler
; of that kind's state).
; HOW: Reads the table's two bytes into zTemp00-01 and jumps through them. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object. Exit: as the code jumped to; A the table's high byte, Y the index, N and Z from A,
; C and V from the kind's subtract and shift.
JumpByKindTable:
    .a8
    .i8
    lda OBJ_KIND,x
    sec
    sbc #$83
    asl a
    tay
    rep #$20
    .a16
    lda JumpByKindTableHandlers,y
    sta <zTemp00
    lda JumpByKindTableJump,y  ; the handler's address less one: the original jumps through zTemp00-01
    pha
    sep #$20
.a8
    lda <zTemp01
    rts

; @original CollectHearts 70:A58D
; WHAT IT DOES: A heart item taken: plays the sound a table at $A5B0 names for its kind less $83, adds the hearts a table at $A5B2 gives to the player's hearts (zField94, decimal, at
; most 99), blends the stage rows (the blend at $9181) and clears the item.
; HOW: SoundCommand, a decimal add, the blend at $9181 (BlendStageRowsOfPlayer or 024F's group's BlendStageScoreAddRows, whichever
; is loaded), a tail jump into ClearObject.
; Untraced: the carry out of the decimal add (the cap of 99, A5A5).
; Entry: X object, Y the sound driver's. Exit: as BlendStageRowsOfPlayer.
CollectHearts:
    .a8
    .i8
    lda OBJ_KIND,x
    sec
    sbc #$83
    tay
    lda CollectHeartsField94s,y
    CALL VecSoundCommand
    sed
    lda <zField94
    clc
    adc CollectHeartsField94Adds,y
    sta <zField94
    bcc CollectHearts_at0
    lda #$99
    sta <zField94
CollectHearts_at0:
    cld
    CALL BlendStageRowsOfPlayer
    JUMP VecClearObject

; @original CollectScoreItem 70:A5B4
; WHAT IT DOES: A score item taken: plays sound $0B, adds the points a table at $A5EB gives (decimal, the two bytes zScoreAddLo and zScoreAddHi, at most 9999) for its kind less $85,
; blends the stage rows, and the item turns into a kind $9F that waits the number of beats its first byte said ($34B8 timer) in state 0.
; HOW: SoundCommand, a decimal add through the two bytes (one 16-bit decimal add: zScoreAddLo-Hi plus the table's byte as a word; the cap $9999 is one word store), the blend at $9181 (BlendStageRowsOfPlayer or 024F's group's BlendStageScoreAddRows, whichever is loaded) with Y kept on the stack.
; Entry: X object, Y the sound driver's. Exit: A $9F, N set, Z clear; C and V as the blend left them.
CollectScoreItem:
    .a8
    .i8
    lda #$0B
    CALL VecSoundCommand
    lda OBJ_KIND,x
    sec
    sbc #$85
    tay
    sed
    lda <zScoreAddLo
    sta <zTemp10
    lda CollectScoreItemScoreAddLoAdds,y
    rep #$20
    .a16
    and #$00FF
    pha                         ; the points as a word
    lda <zScoreAddLo
    clc
    adc 1,s                     ; the 16-bit decimal add: its carry is the cap's test
    sta <zScoreAddLo
    pla
    sep #$20
    .a8
    cld
    bcc CollectScoreItem_at0
    rep #$20
    .a16
    lda #$9999
    sta <zScoreAddLo            ; the cap, one word
    sep #$20
    .a8
CollectScoreItem_at0:
    phy
    CALL BlendStageRowsOfPlayer
    pla
    sta OBJ_WORK_D,x
    lda #$9F
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @original ChangeKindFromTable 70:A5EF
; WHAT IT DOES: An object changes into another kind. Sound $0B plays, the player's byte at $3BD6
; becomes 1, and zField93 takes a byte of the table at $A650 picked by the kind less $80 (its old
; value is the index into the table at $A668 that names the new kind). A zero there clears the object.
; Otherwise the object takes the new kind and state 0 with a timer of $60, is put at the player's place,
; moved 8 up with a borrow, and thrown up at a speed of $FEC0 and sideways by a table pair picked by the
; player's facing.
; HOW: The old zField93 is kept on the stack across the table read; the place copy is made with X and Y swapped (source slot 0, destination the object); the clear is a tail jump into ClearObject. 16-bit: the position less 8 (one word subtract: C and V identical to the original's chain, kept by YKEEP), OBJ_VY and OBJ_VX word stores (the slot doubled in Y or X; C kept by PHP / PLP).
; Entry: X object. Exit: see the wrapper (cleared: A 0, Y the old zField93, C and V from the kind
; less $80; changed: A the sideways speed's low byte, Y the facing's table index, C the facing's top
; bit, V from the borrow into the Y position's high byte).
ChangeKindFromTable:
    .a8
    .i8
    lda #$0B
    CALL VecSoundCommand
    lda <zField93
    pha
    lda #$01
    sta PlayerItemFirstUse
    lda OBJ_KIND,x
    sec
    sbc #$80
    tay
    lda ChangeKindFromTableField93s,y
    sta <zField93
    ply
    lda ChangeKindFromTableKinds,y
    bne ChangeKindFromTable_at0
    JUMP VecClearObject
ChangeKindFromTable_at0:
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    lda #$60
    sta OBJ_INVULN_TIMER,x
    ldy #$00
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    SLOT2
    rep #$20
    .a16
    lda OBJ_Y,y
    sec
    sbc #$0008
    sta OBJ_Y,y                 ; the position up 8: one word subtract (its V is an exit value)
    lda #$FEC0
    sta OBJ_VY,y                ; the Y speed $FEC0
    sep #$20
    .a8
    YKEEP
    lda OBJ_FACING_LEFT
    asl a
    tay                         ; C the facing's top bit (an exit value)
    php
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda ChangeKindFromTableVxLos,y
    sta OBJ_VX,x                ; the X speed, one word from the table
    sep #$20
    .a8
    plx
    plp
    rts

; @original RunObjectState 70:A703
; WHAT IT DOES: One frame of a common object: animates kind $88, takes a pending hit, blinks, then
; runs the handler of the object's state from the table at $A71E.
; HOW: AnimateKind88, EnterHurtStateOnHit, SetBlinkFlash, then the state doubled indexes the table
; (read into zTemp00-01 and jumped through). 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object, Y kept unless AnimateKind88 sets it. Exit: as the handler leaves it; at the jump A
; is the table's high byte, Y the state doubled, N and Z from A, C and V as SetBlinkFlash and the
; earlier calls left them.
RunObjectState:
    .a8
    .i8
    jsr AnimateKind88
    jsr EnterHurtStateOnHit
    jsr SetBlinkFlash
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda RunObjectStateHandlers,y
    sta <zTemp00
    lda RunObjectStateJump,y  ; the handler's address less one: the original jumps through zTemp00-01
    pha
    sep #$20
.a8
    lda <zTemp01
    rts

; @original AnimateKind88 70:A72C
; WHAT IT DOES: For an object of kind $88 only: steps its animation list (at $A745) and keeps the
; frame it shows in OBJ_WORK_E. Any other kind is left alone.
; HOW: Compares the kind with $88; then StepObjectFrames with the list's pointer in zTemp10-11 and a
; copy of the frame byte. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object, Y kept unless the step sets it. Exit: other kind: A the kind, flags of its compare
; with $88; kind $88: A the frame, N and Z from it, C as the step left it (changed), Y as it left it.
AnimateKind88:
    .a8
    .i8
    lda OBJ_KIND,x
    cmp #$88
    bne AnimateKind88_at0
    rep #$20
    .a16
    lda #.loword(AnimateKind88List)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    sta OBJ_WORK_E,x
AnimateKind88_at0:
    rts

; @original SetBlinkFlash 70:A74E
; WHAT IT DOES: Sets an object's flash flag (the palette flash its sprite shows) to $86 on
; alternate beats of the wave counter once its timer has reached $18, and to 0 otherwise.
; HOW: Clears the flag first, then reads the timer and, if it is $18 or more and bit 1 of the
; wave counter is clear, writes $86.
; Entry: X object. Exit: A and flags as the last compare, AND or load left them; X and Y kept.
SetBlinkFlash:
    .a8
    .i8
    stz OBJ_SPRITE_ATTR,x
    lda OBJ_INVULN_TIMER,x
    cmp #$18
    bcc SetBlinkFlash_out
    lda <zWaveCounter
    and #$02
    bne SetBlinkFlash_out
    lda #$86
    sta OBJ_SPRITE_ATTR,x
SetBlinkFlash_out:
    rts

; @original StartKindFromCharacter 70:A764
; WHAT IT DOES: Starts an object whose kind is a pair: a kind $93 with zField90 set becomes kind $84,
; and an object whose kind is already the one the table at $A668 gives for zField93 becomes $84; then
; the record is loaded, slot 0's byte of the OBJ_SPRITE_FLIP column is copied into the object's, and OBJ_WORK_E
; is set from the table at $A79E, row of two bytes by the kind less $84, the second by which character
; plays.
; HOW: Compares and, on equality, stores kind $84; LoadObjectRecord; the row by an add with the
; character.
; Untraced: the two arms that store $84 (the bytes at A76B and A77E) ran in no script.
; Entry: X object. Exit: A the table byte, N and Z from it, C and V from the add of the character,
; Y the table index.
StartKindFromCharacter:
    .a8
    .i8
    lda OBJ_KIND,x
    cmp #$93
    bne StartKindFromCharacter_at0
    lda <zField90
    beq StartKindFromCharacter_at0
    lda #$84
    sta OBJ_KIND,x
StartKindFromCharacter_at0:
    ldy <zField93
    lda StartKindFromCharacterKinds,y
    cmp OBJ_KIND,x
    bne StartKindFromCharacter_at1
    lda #$84
    sta OBJ_KIND,x
StartKindFromCharacter_at1:
    CALL VecLoadObjectRecord
    lda OBJ_SPRITE_FLIP
    sta OBJ_SPRITE_FLIP,x
    lda OBJ_KIND,x
    sec
    sbc #$84
    asl a
    clc
    adc <zCharacter
    tay
    lda StartKindFromCharacterWorkEs,y
    sta OBJ_WORK_E,x
    rts

; @original SettleOnLanding 70:A7BE
; WHAT IT DOES: One frame of a thrown object that stops where it lands: StopOnLanding with a probe height of 0; on landing its life timer is set
; to $F0 and it enters its next state.
; HOW: StopOnLanding, then a store and an INC.
; Entry: X object, Y the probe's column. Exit: the mover's registers, then A $F0 and N, Z from the new state when landed.
SettleOnLanding:
    .a8
    .i8
    lda #$00
    CALL VecStopOnLanding
    bcc SettleOnLanding_at0
    lda #$F0
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
SettleOnLanding_at0:
    rts

; @original LandThenWait 70:A7CE
; WHAT IT DOES: A thrown object on the first screen row is asked to land (StopOnLanding, height 0); its life timer counts down and at zero
; becomes $50 while the object enters its next state.
; HOW: StopOnLanding, DEC, INC. No 16-bit quantity: the position's high byte is tested alone (the slot doubled in Y; C, V and Y kept, SLOT2F / YKEEP).
; Entry: X object, Y the probe's column. Exit: the mover's registers when asked, then the timer's N and Z; at zero A $50 and N, Z from the state.
LandThenWait:
    .a8
    .i8
    SLOT2F
    lda OBJ_Y+1,y               ; the position's high byte alone (byte data)
    YKEEP
    bne LandThenWait_at0
    lda #$00
    CALL VecStopOnLanding
LandThenWait_at0:
    dec OBJ_WORK_D,x
    bne LandThenWait_at1
    lda #$50
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
LandThenWait_at1:
    rts

; @original LandThenClear 70:A7E6
; WHAT IT DOES: As LandThenWait, but at zero the object is cleared; until then its frame is 0, and it shows OBJ_WORK_E on the beats where bit 1
; of the timer is set.
; HOW: StopOnLanding, DEC; the clear is a tail jump into ClearObject. No 16-bit quantity: the position's high byte is tested alone (the slot doubled in Y; C, V and Y kept, SLOT2F / YKEEP).
; Entry: X object, Y the probe's column. Exit: the mover's registers when asked, then the last compare, AND or load.
LandThenClear:
    .a8
    .i8
    SLOT2F
    lda OBJ_Y+1,y               ; the position's high byte alone (byte data)
    YKEEP
    bne LandThenClear_at0
    lda #$00
    CALL VecStopOnLanding
LandThenClear_at0:
    dec OBJ_WORK_D,x
    bne LandThenClear_at1
    JUMP VecClearObject
LandThenClear_at1:
    stz OBJ_FRAME,x
    lda OBJ_WORK_D,x
    and #$02
    beq LandThenClear_at2
    lda OBJ_WORK_E,x
    sta OBJ_FRAME,x
LandThenClear_at2:
    rts

; @original BitMaskFromIndex 70:A855
; WHAT IT DOES: Gives the byte with only bit Y set (1 shifted left Y times; 0 if Y is 8 or more).
; HOW: Shifts a 1 left, counting Y down to 0.
; Entry: Y the bit number. Exit: A the mask; Y 0; Z and C set, N clear (the last compare).
BitMaskFromIndex:
    .a8
    .i8
BitMaskFromIndex032A:                   ; the stage program's copy of the same bytes
BitMaskFromIndex044A:                   ; the stage program's copy of the same bytes
BitMaskFromIndex123B:                   ; the stage program's copy of the same bytes
BitMaskFromIndex12EA:                   ; the stage program's copy of the same bytes
BitMaskFromIndex143A:                   ; the stage program's copy of the same bytes
BitMaskFromIndex1A3B:                   ; the stage program's copy of the same bytes
BitMaskFromIndex1CFA:                   ; the stage program's copy of the same bytes
    lda #$01
BitMaskFromIndex_at0:
    cpy #$00
    beq BitMaskFromIndex_out
    asl a
    dey
    bra BitMaskFromIndex_at0
BitMaskFromIndex_out:
    rts

; @original StartThrownItem 70:A92E
; @stop A95E
; WHAT IT DOES: A thrown item: from state 0 it loads its record, takes its frame from a table by its
; life timer and its speeds from a four-byte row of the table at $A95E picked by OBJ_WORK_E; in any other
; state it goes on as DropOffScreen.
; HOW: Tables read from the disc (bank 70) by address; the other states are a tail branch into DropOffScreen. 16-bit: OBJ_VX and OBJ_VY are word copies from the row (the slot doubled in X, X pushed and pulled; C kept by PHP / PLP, N and Z set again from A).
; Entry: X object. Exit: started: A the last speed byte, Y the row's start, C bit 6 of OBJ_WORK_E, N and
; Z from A; else as DropOffScreen.
StartThrownItem:
    .a8
    .i8
    lda OBJ_STATE,x
    bne DropOffScreen
    CALL VecLoadObjectRecord
    ldy OBJ_WORK_D,x
    lda StartThrownItemFrames,y
    sta OBJ_FRAME,x
    lda OBJ_WORK_E,x
    asl a
    asl a
    tay
    php                         ; C (bit 6 of OBJ_WORK_E) is an exit value
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StartThrownItemVxLos,y
    sta OBJ_VX,x
    lda StartThrownItemVyLos,y
    sta OBJ_VY,x                ; the two speeds, word copies from the row
    sep #$20
    .a8
    plx
    plp
    ora #$00                    ; A the last speed byte (VY's low), N and Z from it, as the original
    rts

; @original DropOffScreen 70:A980
; WHAT IT DOES: A thrown object's frame: when it is below the first screen (Y high byte above 0 and
; not negative) it is cleared; otherwise gravity takes its speed up and it moves by its velocity.
; HOW: The clear and the move are tail jumps (ClearObject, ApplyVelocity); gravity is ApplyGravityUnlimited. No 16-bit quantity: the position's high byte is tested alone (the slot doubled in Y; A, flags and Y kept, SLOT2F / YKEEP).
; Entry: X object. Exit: cleared: A the Y high byte, N and Z from it; else as ApplyVelocity.
DropOffScreen:
    .a8
    .i8
    SLOT2F
    lda OBJ_Y+1,y               ; the position's high byte alone (byte data)
    YKEEP
    beq DropOffScreen_at0
    bmi DropOffScreen_at0
    JUMP VecClearObject
DropOffScreen_at0:
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original StartScorePickup 70:A9A8
; WHAT IT DOES: Loads the object's record, clears its facing and adds the score a table at $A9E1 gives for its timer (two bytes of BCD); when that carries over
; the mark the score tests for it the player gets an extra life (GiveExtraLife). The frame comes from a table at $A9DC by the timer, the angle OBJ_WORK_E is $18 and the Y speed $FE00.
; HOW: LoadObjectRecord, AddScoreWord, GiveExtraLife, table reads (bank 70). 16-bit: the points (zTemp00-01) are one word copy from the table, OBJ_VY one word store (the slot doubled in X, X pushed and pulled; Y kept). Flags at exit: dead (the object loop ignores them).
; Entry: X object, Y the sound driver's. Exit: see the wrapper.
StartScorePickup:
    .a8
    .i8
    CALL VecLoadObjectRecord
    stz OBJ_FACING_LEFT,x
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda StartScorePickupTemp00s,y
    sta <zTemp00                ; the points to add (BCD), one word
    sep #$20
    .a8
    CALL VecAddScoreWord
    bcc StartScorePickup_at0
    CALL GiveExtraLife
StartScorePickup_at0:
    ldy OBJ_WORK_D,x
    lda StartScorePickupFrames,y
    sta OBJ_FRAME,x
    lda #$18
    sta OBJ_WORK_E,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FE00
    sta OBJ_VY,x                ; the Y speed $FE00
    sep #$20
    .a8
    plx
    rts

; @original FallThenState 70:A9EB
; WHAT IT DOES: Moves an object down by its Y speed; OBJ_WORK_E counts down and at zero becomes $10
; while the object moves on one state.
; HOW: ApplyVelocityY, then DEC of OBJ_WORK_E.
; Entry: X object. Exit: the move's registers, then N and Z of the count; at zero A $10 and N, Z of
; the new state.
FallThenState:
    .a8
    .i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_E,x
    bne FallThenState_at0
    lda #$10
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
FallThenState_at0:
    rts

; @original ClearWhenCountEnds 70:A9FC
; WHAT IT DOES: OBJ_WORK_E counts down; at zero the object is cleared.
; HOW: DEC; the clear is a tail jump into ClearObject.
; Entry: X object. Exit: N and Z of the count; A, Y and the rest kept.
ClearWhenCountEnds:
    .a8
    .i8
    dec OBJ_WORK_E,x
    bne ClearWhenCountEnds_at0
    JUMP VecClearObject
ClearWhenCountEnds_at0:
    rts

; The other banks' dispatch copies below are superseded by snes/game/object_banks.s (each stage's own bank, its own kind table): kept out of the
; build, not deleted.
.if 0
; @original DispatchByKind07D9 70:A313
; WHAT IT DOES: Sends an object to the code its kind names, as DispatchByKind0259 does, for the overlay at sector 07D9: the
; table at $AA72 holds one address per kind, kind 1 first. Kind 0 does nothing.
; HOW: As DispatchByKind0259: the original's table word to zTemp00-01, the port's table KindHandlerJump07D9 (address less one)
; pushed and an RTS to it, with A the table's high byte and Y the table index as the original has them at its jump.
; Entry: X object. Exit: as the code jumped to; at the jump A the table's high byte, Y the table index, N and Z from A, C bit 7
; of kind less 1. Kind 0: A 0, Z set.
DispatchByKind07D9:
    .a8
    .i8
    lda OBJ_KIND,x
    beq DispatchByKind07D9_at0
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda KindHandlers07D9,y
    sta <zTemp00
    lda KindHandlerJump07D9,y
    pha
    sep #$20
.a8
    lda <zTemp01
    rts
DispatchByKind07D9_at0:
    rts

; The handlers of the overlay at sector 07D9 by (kind - 1), each one less than the address to jump to: the disc's table at $AA72, 77 entries
; for the kinds 1-77, then the ones without a handler (the original's words there are the data that follows the table).
KindHandlerJump07D9:
    .addr StepReleaseOnHit-1, NEAR_StageObjectRemove-1, HurtCheckThenJumpByState-1, RunObjectState-1      ; kinds 1-4
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 5-8
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 9-12
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 13-16
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, DispatchNoHandler-1      ; kinds 17-20
    .addr DispatchNoHandler-1, DispatchNoHandler-1, NEAR_TilePieceObject07DA-1, DispatchNoHandler-1      ; kinds 21-24
    .addr NEAR_StageGateByState-1, StartThrownItem-1, StepFallingItem-1, StepFallingItem-1      ; kinds 25-28
    .addr StepFallingItem-1, StepFallingItem-1, NEAR_JumpByStateTable051A190-1, NEAR_CountCheckThenByState07DB-1      ; kinds 29-32
    .addr NEAR_CountThenByState07DB6FC-1, NEAR_FlagThenByState07DB78E-1, NEAR_StartLobTowardPlayer-1, NEAR_FallAnimatedThenBecomeKind9B-1      ; kinds 33-36
    .addr NEAR_ThrowFromHandAndMove07DB-1, NEAR_ByState07DABE5E-1, NEAR_ByState07DABF8E-1, NEAR_SpawnWhenSlotsFree07DD-1      ; kinds 37-40
    .addr NEAR_ByState07DAC45D-1, NEAR_HitsThenByState07DC014-1, NEAR_CheckHeadThenByState07DD-1, NEAR_CountHitsThenByState07DD-1      ; kinds 41-44
    .addr NEAR_AscendHitThenByState07DE-1, NEAR_DieCheckThenByState07DE-1, NEAR_DroppedBoneRise07DE-1, NEAR_EmitAfterWait07DD-1      ; kinds 45-48
    .addr NEAR_StepThenByState07DDC5EB-1, NEAR_FlickeringTorch07E0-1, NEAR_HitThenByState07DDC6E1-1, NEAR_ByState07DECA31-1      ; kinds 49-52
    .addr NEAR_ByState07DEC934-1, NEAR_StageTriggerObject-1, NEAR_EmitFourThenWait07DE-1, NEAR_StandWithBox07DF-1      ; kinds 53-56
    .addr NEAR_ByState07DFD52D-1, NEAR_ByState07DFD402-1, DispatchNoHandler-1, NEAR_PictureByArgument07E0-1      ; kinds 57-60
    .addr NEAR_FallingSpikeTrap07E0-1, NEAR_ByState07DAABDD-1, NEAR_FallAfterWaitList07DA-1, NEAR_ByState07E0D929-1      ; kinds 61-64
    .addr DispatchNoHandler-1, NEAR_FloatingLanterns07DA-1, NEAR_StageTriggerObjectB-1, NEAR_PaletteSwapEveryThird07DA-1      ; kinds 65-68
    .addr NEAR_ByState07DAAF5D-1, NEAR_CandleBox07DF-1, NEAR_TrailedOrbit07DB-1, NEAR_LinkLoadThenFollow07DB-1      ; kinds 69-72
    .addr NEAR_ByState07DAB1F0-1, NEAR_ByState07DAB261-1, NEAR_RaisedWhenFlag07E0-1, NEAR_StageTriggerObjectB-1      ; kinds 73-76
    .addr NEAR_ExpandListsForPart3_07DB-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 77-80
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 81-84
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 85-88
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 89-92
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 93-96
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 97-100
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 101-104
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 105-108
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 109-112
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 113-116
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 117-120
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 121-124
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 125-128

; @original DispatchByKind0889 70:A313
; WHAT IT DOES: Sends an object to the code its kind names, as DispatchByKind0259 does, for the overlay at sector 0889: the
; table at $AA35 holds one address per kind, kind 1 first. Kind 0 does nothing.
; HOW: As DispatchByKind0259: the original's table word to zTemp00-01, the port's table KindHandlerJump0889 (address less one)
; pushed and an RTS to it, with A the table's high byte and Y the table index as the original has them at its jump.
; Entry: X object. Exit: as the code jumped to; at the jump A the table's high byte, Y the table index, N and Z from A, C bit 7
; of kind less 1. Kind 0: A 0, Z set.
DispatchByKind0889:
    .a8
    .i8
    lda OBJ_KIND,x
    beq DispatchByKind0889_at0
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda KindHandlers0889,y
    sta <zTemp00
    lda KindHandlerJump0889,y
    pha
    sep #$20
.a8
    lda <zTemp01
    rts
DispatchByKind0889_at0:
    rts

; The handlers of the overlay at sector 0889 by (kind - 1), each one less than the address to jump to: the disc's table at $AA35, 47 entries
; for the kinds 1-47, then the ones without a handler (the original's words there are the data that follows the table).
KindHandlerJump0889:
    .addr StepReleaseOnHit-1, NEAR_StageObjectRemove-1, HurtCheckThenJumpByState-1, RunObjectState-1      ; kinds 1-4
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 5-8
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 9-12
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 13-16
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, DispatchNoHandler-1      ; kinds 17-20
    .addr DispatchNoHandler-1, DispatchNoHandler-1, NEAR_TilePieceObject088A-1, DispatchNoHandler-1      ; kinds 21-24
    .addr NEAR_JumpByStateTable12D04CD-1, StartThrownItem-1, StepFallingItem-1, StepFallingItem-1      ; kinds 25-28
    .addr StepFallingItem-1, StepFallingItem-1, NEAR_JumpByStateTable051A190-1, NEAR_RunAndRecordPath088A-1      ; kinds 29-32
    .addr NEAR_RiderOfSlot0_088C-1, NEAR_StartThenWaitForField83-1, NEAR_MoveOrAimShot088B-1, NEAR_JumpByStateTable088A304-1      ; kinds 33-36
    .addr NEAR_StartThenFallAlongList-1, NEAR_LoadThenByWorkOverOrigin088B-1, NEAR_JumpByStateTable088A37F-1, NEAR_JumpByStateTable088A4E4-1      ; kinds 37-40
    .addr NEAR_FollowSlot10WithHitBox-1, NEAR_StartFrameByArgSet6_088C-1, NEAR_JumpByStateTable088B7FF-1, NEAR_LoadSpeedThenFall088C-1      ; kinds 41-44
    .addr NEAR_SubStepPickup088C7CB-1, NEAR_FlungObject088D-1, NEAR_LoadScriptInStageFiveClear088C-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 45-48
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 49-52
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 53-56
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 57-60
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 61-64
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 65-68
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 69-72
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 73-76
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 77-80
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 81-84
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 85-88
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 89-92
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 93-96
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 97-100
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 101-104
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 105-108
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 109-112
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 113-116
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 117-120
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 121-124
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 125-128

; @original DispatchByKind0A99 70:A313
; WHAT IT DOES: Sends an object to the code its kind names, as DispatchByKind0259 does, for the overlay at sector 0A99: the
; table at $AB77 holds one address per kind, kind 1 first. Kind 0 does nothing.
; HOW: As DispatchByKind0259: the original's table word to zTemp00-01, the port's table KindHandlerJump0A99 (address less one)
; pushed and an RTS to it, with A the table's high byte and Y the table index as the original has them at its jump.
; Entry: X object. Exit: as the code jumped to; at the jump A the table's high byte, Y the table index, N and Z from A, C bit 7
; of kind less 1. Kind 0: A 0, Z set.
DispatchByKind0A99:
    .a8
    .i8
    lda OBJ_KIND,x
    beq DispatchByKind0A99_at0
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda KindHandlers0A99,y
    sta <zTemp00
    lda KindHandlerJump0A99,y
    pha
    sep #$20
.a8
    lda <zTemp01
    rts
DispatchByKind0A99_at0:
    rts

; The handlers of the overlay at sector 0A99 by (kind - 1), each one less than the address to jump to: the disc's table at $AB77, 78 entries
; for the kinds 1-78, then the ones without a handler (the original's words there are the data that follows the table).
KindHandlerJump0A99:
    .addr StepReleaseOnHit-1, NEAR_StageObjectRemove-1, HurtCheckThenJumpByState-1, RunObjectState-1      ; kinds 1-4
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 5-8
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 9-12
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 13-16
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, DispatchNoHandler-1      ; kinds 17-20
    .addr DispatchNoHandler-1, DispatchNoHandler-1, NEAR_TilePieceObject0A9A-1, DispatchNoHandler-1      ; kinds 21-24
    .addr NEAR_StageGateByState-1, StartThrownItem-1, StepFallingItem-1, StepFallingItem-1      ; kinds 25-28
    .addr StepFallingItem-1, StepFallingItem-1, NEAR_JumpByStateTable051A190-1, NEAR_StageTriggerObject-1      ; kinds 29-32
    .addr NEAR_FlipPlayerBySide0A9C-1, NEAR_ShowFrameByArg0A9C-1, NEAR_LoadAndLockScroll0A9C-1, NEAR_FaceBreakAndRun-1      ; kinds 33-36
    .addr NEAR_FollowPartner-1, NEAR_StartKind27InXRange0A9D-1, NEAR_EnterFromScreenEdge0A9D-1, DispatchNoHandler-1      ; kinds 37-40
    .addr NEAR_FlipThenRunState0A9D-1, NEAR_PlaceAndStartSixKind2B0A9A-1, NEAR_RunByState0A9A-1, NEAR_HitCheckThenRunState0A9E-1      ; kinds 41-44
    .addr NEAR_LeapTowardPlayer0A9E-1, NEAR_FlyThenBecomeKind9B0A9E-1, NEAR_SpawnKind2AWhenRoom0A9A-1, NEAR_RunStateUnlessSlowed0A9E-1      ; kinds 45-48
    .addr NEAR_RunByState0A9F_010-1, NEAR_ByStateThenFollow0A9F-1, NEAR_TimedListFollowParent0A9F-1, NEAR_CarryChecksThenByState0A9F-1      ; kinds 49-52
    .addr NEAR_StartHighThenRise0A9F-1, NEAR_ChecksThenByState0A9F-1, NEAR_FollowKind36HitBox0AA0-1, NEAR_HopTowardPlayer0AA0-1      ; kinds 53-56
    .addr NEAR_RunByState0AA0-1, NEAR_BreakIntoArgKind0A9C-1, NEAR_HitCheckThenRunState0AA0-1, NEAR_TurnOnFifthHit0A9C-1      ; kinds 57-60
    .addr NEAR_RunByState0A9B_379-1, NEAR_RunByState0A9B_3D0-1, NEAR_SinkPairWhileStoodOn0A9C-1, NEAR_StageTriggerObjectB-1      ; kinds 61-64
    .addr NEAR_FillSevenWithThreeThenClear0A9C-1, NEAR_StageTriggerObjectB-1, NEAR_ShakeThenDropOnPair0A9C-1, NEAR_FallWhenSlotBeforeGone0A9C-1      ; kinds 65-68
    .addr NEAR_RunByState0A9B_419-1, NEAR_BuildListsUntilScrollY6_0A9B-1, DispatchNoHandler-1, NEAR_BreakAfterFiveHits0A9B-1      ; kinds 69-72
    .addr NEAR_StartWithTwoKindCB0A9B-1, NEAR_ArcAndShedKind9B0A9B-1, NEAR_SteerAroundSlotPoint0A9C-1, DispatchNoHandler-1      ; kinds 73-76
    .addr NEAR_RunByState0A9B_560-1, NEAR_KnockBackAndBurst0A9B-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 77-80
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 81-84
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 85-88
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 89-92
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 93-96
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 97-100
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 101-104
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 105-108
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 109-112
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 113-116
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 117-120
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 121-124
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 125-128

; @original DispatchByKind0CA9 70:A313
; WHAT IT DOES: Sends an object to the code its kind names, as DispatchByKind0259 does, for the overlay at sector 0CA9: the
; table at $AB9D holds one address per kind, kind 1 first. Kind 0 does nothing.
; HOW: As DispatchByKind0259: the original's table word to zTemp00-01, the port's table KindHandlerJump0CA9 (address less one)
; pushed and an RTS to it, with A the table's high byte and Y the table index as the original has them at its jump.
; Entry: X object. Exit: as the code jumped to; at the jump A the table's high byte, Y the table index, N and Z from A, C bit 7
; of kind less 1. Kind 0: A 0, Z set.
DispatchByKind0CA9:
    .a8
    .i8
    lda OBJ_KIND,x
    beq DispatchByKind0CA9_at0
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda KindHandlers0CA9,y
    sta <zTemp00
    lda KindHandlerJump0CA9,y
    pha
    sep #$20
.a8
    lda <zTemp01
    rts
DispatchByKind0CA9_at0:
    rts

; The handlers of the overlay at sector 0CA9 by (kind - 1), each one less than the address to jump to: the disc's table at $AB9D, 47 entries
; for the kinds 1-47, then the ones without a handler (the original's words there are the data that follows the table).
KindHandlerJump0CA9:
    .addr StepReleaseOnHit-1, NEAR_StageObjectRemove-1, HurtCheckThenJumpByState-1, RunObjectState-1      ; kinds 1-4
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 5-8
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 9-12
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 13-16
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, DispatchNoHandler-1      ; kinds 17-20
    .addr DispatchNoHandler-1, DispatchNoHandler-1, NEAR_TilePieceObject0CAA-1, DispatchNoHandler-1      ; kinds 21-24
    .addr NEAR_JumpByStateTable12D04CD-1, StartThrownItem-1, StepFallingItem-1, StepFallingItem-1      ; kinds 25-28
    .addr StepFallingItem-1, StepFallingItem-1, NEAR_JumpByStateTable051A190-1, NEAR_StageTriggerObject-1      ; kinds 29-32
    .addr NEAR_WatchVramForMark-1, NEAR_ShatterOnHits-1, NEAR_JumpByStateTable0CAB12F-1, NEAR_StepWithGuardTable-1      ; kinds 33-36
    .addr NEAR_FollowAndFacePlayer-1, NEAR_StartSideDrifter-1, NEAR_JumpByStateTable0CAC47A-1, NEAR_StartSoundedPiece-1      ; kinds 37-40
    .addr NEAR_StartScatteringPiece-1, NEAR_JumpByStateTable0CAC59D-1, NEAR_JumpByStateTable0CAC6C3-1, NEAR_JumpByStateTable0CAC7BE-1      ; kinds 41-44
    .addr NEAR_SparkPop0CAD-1, NEAR_SubStepPickup0CAA6DC-1, NEAR_FlungObject0CAB-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 45-48
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 49-52
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 53-56
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 57-60
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 61-64
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 65-68
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 69-72
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 73-76
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 77-80
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 81-84
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 85-88
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 89-92
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 93-96
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 97-100
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 101-104
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 105-108
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 109-112
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 113-116
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 117-120
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 121-124
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 125-128

; @original DispatchByKind0E09 70:A313
; WHAT IT DOES: Sends an object to the code its kind names, as DispatchByKind0259 does, for the overlay at sector 0E09: the
; table at $AAAA holds one address per kind, kind 1 first. Kind 0 does nothing.
; HOW: As DispatchByKind0259: the original's table word to zTemp00-01, the port's table KindHandlerJump0E09 (address less one)
; pushed and an RTS to it, with A the table's high byte and Y the table index as the original has them at its jump.
; Entry: X object. Exit: as the code jumped to; at the jump A the table's high byte, Y the table index, N and Z from A, C bit 7
; of kind less 1. Kind 0: A 0, Z set.
DispatchByKind0E09:
    .a8
    .i8
    lda OBJ_KIND,x
    beq DispatchByKind0E09_at0
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda KindHandlers0E09,y
    sta <zTemp00
    lda KindHandlerJump0E09,y
    pha
    sep #$20
.a8
    lda <zTemp01
    rts
DispatchByKind0E09_at0:
    rts

; The handlers of the overlay at sector 0E09 by (kind - 1), each one less than the address to jump to: the disc's table at $AAAA, 43 entries
; for the kinds 1-43, then the ones without a handler (the original's words there are the data that follows the table).
KindHandlerJump0E09:
    .addr StepReleaseOnHit-1, NEAR_StageObjectRemove-1, HurtCheckThenJumpByState-1, RunObjectState-1      ; kinds 1-4
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 5-8
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 9-12
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 13-16
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, DispatchNoHandler-1      ; kinds 17-20
    .addr DispatchNoHandler-1, DispatchNoHandler-1, NEAR_TilePieceObject0E0A-1, DispatchNoHandler-1      ; kinds 21-24
    .addr NEAR_JumpByStateTable12D04CD-1, StartThrownItem-1, StepFallingItem-1, StepFallingItem-1      ; kinds 25-28
    .addr StepFallingItem-1, StepFallingItem-1, NEAR_JumpByStateTable051A190-1, NEAR_StartFrameByArgSet6_0E0A-1      ; kinds 29-32
    .addr NEAR_SubStepPickup0E0A4A0-1, NEAR_FlungObject0E0A-1, NEAR_CheckedJump0E0B040-1, NEAR_CopyPlaceAndHitBoxOfSlot10-1      ; kinds 33-36
    .addr NEAR_CheckThenJump0E0C0CC-1, NEAR_LoadHeadingByArg0E0C-1, NEAR_LoadThenSwingAndDrop-1, NEAR_LoadRandomFall0E0C-1      ; kinds 37-40
    .addr NEAR_LoadOrListThenClear0E0C-1, NEAR_CheckedJump0E0C4A8-1, NEAR_JumpByStateTable0E0C5C0-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 41-44
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 45-48
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 49-52
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 53-56
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 57-60
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 61-64
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 65-68
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 69-72
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 73-76
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 77-80
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 81-84
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 85-88
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 89-92
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 93-96
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 97-100
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 101-104
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 105-108
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 109-112
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 113-116
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 117-120
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 121-124
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 125-128

; @original DispatchByKind10C9 70:A313
; WHAT IT DOES: Sends an object to the code its kind names, as DispatchByKind0259 does, for the overlay at sector 10C9: the
; table at $AB4A holds one address per kind, kind 1 first. Kind 0 does nothing.
; HOW: As DispatchByKind0259: the original's table word to zTemp00-01, the port's table KindHandlerJump10C9 (address less one)
; pushed and an RTS to it, with A the table's high byte and Y the table index as the original has them at its jump.
; Entry: X object. Exit: as the code jumped to; at the jump A the table's high byte, Y the table index, N and Z from A, C bit 7
; of kind less 1. Kind 0: A 0, Z set.
DispatchByKind10C9:
    .a8
    .i8
    lda OBJ_KIND,x
    beq DispatchByKind10C9_at0
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda KindHandlers10C9,y
    sta <zTemp00
    lda KindHandlerJump10C9,y
    pha
    sep #$20
.a8
    lda <zTemp01
    rts
DispatchByKind10C9_at0:
    rts

; The handlers of the overlay at sector 10C9 by (kind - 1), each one less than the address to jump to: the disc's table at $AB4A, 48 entries
; for the kinds 1-48, then the ones without a handler (the original's words there are the data that follows the table).
KindHandlerJump10C9:
    .addr StepReleaseOnHit-1, NEAR_StageObjectRemove-1, HurtCheckThenJumpByState-1, RunObjectState-1      ; kinds 1-4
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 5-8
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 9-12
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 13-16
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, DispatchNoHandler-1      ; kinds 17-20
    .addr DispatchNoHandler-1, DispatchNoHandler-1, NEAR_TilePieceObject101A-1, DispatchNoHandler-1      ; kinds 21-24
    .addr NEAR_JumpByStateTable12D04CD-1, StartThrownItem-1, StepFallingItem-1, StepFallingItem-1      ; kinds 25-28
    .addr StepFallingItem-1, StepFallingItem-1, NEAR_JumpByStateTable051A190-1, NEAR_StartFrameByArgSet6_10CD-1      ; kinds 29-32
    .addr NEAR_JumpByStateTable10CD319-1, NEAR_StageTriggerObjectB-1, NEAR_RearmWhileLow10CD-1, NEAR_LoadAboveByWork10CD-1      ; kinds 33-36
    .addr NEAR_PieceChannelByFrame10CB-1, NEAR_JumpByStateTable10CD019-1, NEAR_LoadAimScattered10CD-1, NEAR_LaunchByArg10CC-1      ; kinds 37-40
    .addr NEAR_SubStepPickup10CA723-1, NEAR_FlungObject10CB-1, NEAR_LoadThenFallAndFlash-1, NEAR_LoadOrChannelWhenFrame71_10CD-1      ; kinds 41-44
    .addr NEAR_ArmOfSlot10_10CC-1, NEAR_LoadArcBySlot10CD-1, NEAR_LoadAimByFacing10CC-1, NEAR_LoadOrFallList10CC-1      ; kinds 45-48
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 49-52
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 53-56
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 57-60
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 61-64
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 65-68
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 69-72
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 73-76
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 77-80
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 81-84
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 85-88
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 89-92
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 93-96
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 97-100
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 101-104
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 105-108
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 109-112
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 113-116
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 117-120
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 121-124
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 125-128

; @original DispatchByKind12D9 70:A313
; WHAT IT DOES: Sends an object to the code its kind names, as DispatchByKind0259 does, for the overlay at sector 12D9: the
; table at $ABAF holds one address per kind, kind 1 first. Kind 0 does nothing.
; HOW: As DispatchByKind0259: the original's table word to zTemp00-01, the port's table KindHandlerJump12D9 (address less one)
; pushed and an RTS to it, with A the table's high byte and Y the table index as the original has them at its jump.
; Entry: X object. Exit: as the code jumped to; at the jump A the table's high byte, Y the table index, N and Z from A, C bit 7
; of kind less 1. Kind 0: A 0, Z set.
DispatchByKind12D9:
    .a8
    .i8
    lda OBJ_KIND,x
    beq DispatchByKind12D9_at0
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda KindHandlers12D9,y
    sta <zTemp00
    lda KindHandlerJump12D9,y
    pha
    sep #$20
.a8
    lda <zTemp01
    rts
DispatchByKind12D9_at0:
    rts

; The handlers of the overlay at sector 12D9 by (kind - 1), each one less than the address to jump to: the disc's table at $ABAF, 60 entries
; for the kinds 1-60, then the ones without a handler (the original's words there are the data that follows the table).
KindHandlerJump12D9:
    .addr StepReleaseOnHit-1, NEAR_StageObjectRemove-1, HurtCheckThenJumpByState-1, RunObjectState-1      ; kinds 1-4
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 5-8
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 9-12
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 13-16
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, DispatchNoHandler-1      ; kinds 17-20
    .addr DispatchNoHandler-1, DispatchNoHandler-1, NEAR_TilePieceObject12DA-1, DispatchNoHandler-1      ; kinds 21-24
    .addr NEAR_JumpByStateTable12D04CD-1, StartThrownItem-1, StepFallingItem-1, StepFallingItem-1      ; kinds 25-28
    .addr StepFallingItem-1, StepFallingItem-1, NEAR_JumpByStateTable051A190-1, NEAR_StartFrameByArgSet6_12DF-1      ; kinds 29-32
    .addr NEAR_RunTimerThenStep12DF-1, NEAR_SpewAndSettle12DA-1, NEAR_JumpByStateTable12DB120-1, NEAR_JumpByStateTable12DA71E-1      ; kinds 33-36
    .addr NEAR_JumpByStateTable12DB2AC-1, NEAR_LoadSplash12DB-1, NEAR_JumpByStateTable12DA793-1, NEAR_CheckedJump12DB418-1      ; kinds 37-40
    .addr NEAR_HomingBit12DC-1, NEAR_CheckedJump12DC0C8-1, NEAR_LoadPieceByWork12DB-1, NEAR_LeadTrail12DC-1      ; kinds 41-44
    .addr NEAR_StateWhileOwner12DD-1, NEAR_ScatterFromSlot16_12DD-1, NEAR_JumpByStateTable12DD199-1, NEAR_StartAngleByFacingArg12DD-1      ; kinds 45-48
    .addr NEAR_CheckedJump12DD358-1, NEAR_BoxByLeader12DD-1, NEAR_FlyOverWater12DD-1, NEAR_CarryThenByState12DD-1      ; kinds 49-52
    .addr NEAR_AnimateByWorkDThenState12DE-1, NEAR_PopThenRise12DE-1, NEAR_CheckedJump12DE24C-1, DispatchNoHandler-1      ; kinds 53-56
    .addr NEAR_FallingBit12DE-1, NEAR_LoadAimFromAbove12DE-1, NEAR_ShieldOnSlot10_12DE-1, DispatchNoHandler-1      ; kinds 57-60
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 61-64
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 65-68
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 69-72
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 73-76
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 77-80
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 81-84
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 85-88
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 89-92
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 93-96
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 97-100
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 101-104
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 105-108
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 109-112
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 113-116
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 117-120
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 121-124
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 125-128

; @original DispatchByKind16C9 70:A313
; WHAT IT DOES: Sends an object to the code its kind names, as DispatchByKind0259 does, for the overlay at sector 16C9: the
; table at $AB0D holds one address per kind, kind 1 first. Kind 0 does nothing.
; HOW: As DispatchByKind0259: the original's table word to zTemp00-01, the port's table KindHandlerJump16C9 (address less one)
; pushed and an RTS to it, with A the table's high byte and Y the table index as the original has them at its jump.
; Entry: X object. Exit: as the code jumped to; at the jump A the table's high byte, Y the table index, N and Z from A, C bit 7
; of kind less 1. Kind 0: A 0, Z set.
DispatchByKind16C9:
    .a8
    .i8
    lda OBJ_KIND,x
    beq DispatchByKind16C9_at0
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda KindHandlers16C9,y
    sta <zTemp00
    lda KindHandlerJump16C9,y
    pha
    sep #$20
.a8
    lda <zTemp01
    rts
DispatchByKind16C9_at0:
    rts

; The handlers of the overlay at sector 16C9 by (kind - 1), each one less than the address to jump to: the disc's table at $AB0D, 44 entries
; for the kinds 1-44, then the ones without a handler (the original's words there are the data that follows the table).
KindHandlerJump16C9:
    .addr StepReleaseOnHit-1, NEAR_StageObjectRemove-1, HurtCheckThenJumpByState-1, RunObjectState-1      ; kinds 1-4
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 5-8
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 9-12
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 13-16
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, DispatchNoHandler-1      ; kinds 17-20
    .addr DispatchNoHandler-1, DispatchNoHandler-1, NEAR_TilePieceObject16CA-1, DispatchNoHandler-1      ; kinds 21-24
    .addr NEAR_JumpByStateTable12D04CD-1, StartThrownItem-1, StepFallingItem-1, StepFallingItem-1      ; kinds 25-28
    .addr StepFallingItem-1, StepFallingItem-1, NEAR_JumpByStateTable051A190-1, NEAR_StartFrameByArgSet6_16CC-1      ; kinds 29-32
    .addr NEAR_CountHitsThenState16CB-1, NEAR_LoadThenScatterAlongList-1, NEAR_JumpByStateTable16CC06E-1, NEAR_StateWhileOwner16CC-1      ; kinds 33-36
    .addr NEAR_FollowSlot16ThenHold16CC-1, NEAR_JumpByStateTable16CC36D-1, NEAR_JumpByStateTable16CB76A-1, NEAR_JumpByStateTable16CC3F4-1      ; kinds 37-40
    .addr NEAR_SubStepPickup16CA6FC-1, NEAR_FlungObject16CB-1, NEAR_DropThenScatter16CC-1, NEAR_LoadByArgTables16CC-1      ; kinds 41-44
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 45-48
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 49-52
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 53-56
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 57-60
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 61-64
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 65-68
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 69-72
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 73-76
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 77-80
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 81-84
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 85-88
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 89-92
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 93-96
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 97-100
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 101-104
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 105-108
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 109-112
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 113-116
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 117-120
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 121-124
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 125-128

.endif
; @original DispatchByKind18D9 70:A313
; WHAT IT DOES: Sends an object to the code its kind names, as DispatchByKind0259 does, for the overlay at sector 18D9: the
; table at $AAD5 holds one address per kind, kind 1 first. Kind 0 does nothing.
; HOW: As DispatchByKind0259: the original's table word to zTemp00-01, the port's table KindHandlerJump18D9 (address less one)
; pushed and an RTS to it, with A the table's high byte and Y the table index as the original has them at its jump.
; Entry: X object. Exit: as the code jumped to; at the jump A the table's high byte, Y the table index, N and Z from A, C bit 7
; of kind less 1. Kind 0: A 0, Z set.
DispatchByKind18D9:
    .a8
    .i8
    lda OBJ_KIND,x
    beq DispatchByKind18D9_at0
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda KindHandlers18D9,y
    sta <zTemp00
    lda KindHandlerJump18D9,y
    pha
    sep #$20
.a8
    lda <zTemp01
    rts
DispatchByKind18D9_at0:
    rts

; The handlers of the overlay at sector 18D9 by (kind - 1), each one less than the address to jump to: the disc's table at $AAD5, 50 entries
; for the kinds 1-50, then the ones without a handler (the original's words there are the data that follows the table).
KindHandlerJump18D9:
    .addr StepReleaseOnHit-1, NEAR_StageObjectRemove-1, HurtCheckThenJumpByState-1, RunObjectState-1      ; kinds 1-4
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 5-8
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 9-12
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, RunObjectState-1      ; kinds 13-16
    .addr RunObjectState-1, RunObjectState-1, RunObjectState-1, DispatchNoHandler-1      ; kinds 17-20
    .addr DispatchNoHandler-1, DispatchNoHandler-1, NEAR_TilePieceObject18DA-1, DispatchNoHandler-1      ; kinds 21-24
    .addr NEAR_JumpByStateTable12D04CD-1, StartThrownItem-1, StepFallingItem-1, StepFallingItem-1      ; kinds 25-28
    .addr StepFallingItem-1, StepFallingItem-1, NEAR_JumpByStateTable051A190-1, NEAR_StartFrameByArgSet6_18DD-1      ; kinds 29-32
    .addr NEAR_StageTriggerObject-1, NEAR_LoadRecordAtX80-1, NEAR_StageTriggerObjectB-1, NEAR_ChannelByFrame18DB-1      ; kinds 33-36
    .addr NEAR_ShieldOfLeader18DC-1, NEAR_LoadSoundByArg18DC-1, NEAR_LoadThenList18DC_54D-1, NEAR_LoadWaver18DC-1      ; kinds 37-40
    .addr NEAR_CheckedJump18DC2D0-1, NEAR_LoadScatterByArg18DC-1, NEAR_JumpByStateTable18DD134-1, NEAR_LoadAngleByArg18DC-1      ; kinds 41-44
    .addr NEAR_LoadAimByFacing18DC-1, NEAR_LoadRandomUp18DC-1, NEAR_LoadOrbiter18DD-1, NEAR_SubStepPickup18DA704-1      ; kinds 45-48
    .addr NEAR_FlungObject18DB-1, NEAR_BubbleAtRandom18DD-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 49-52
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 53-56
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 57-60
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 61-64
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 65-68
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 69-72
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 73-76
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 77-80
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 81-84
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 85-88
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 89-92
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 93-96
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 97-100
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 101-104
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 105-108
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 109-112
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 113-116
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 117-120
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 121-124
    .addr NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1, NEAR_DispatchKindWithoutHandler-1      ; kinds 125-128
