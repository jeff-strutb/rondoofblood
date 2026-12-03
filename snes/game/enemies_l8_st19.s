; enemies_l8_st19: asm/rondo/object/enemies_l8_st19.s converted for the SA-1, every routine of the original. Conventions: snes/game/CONVENTIONS.md;
; the tables the routines read are the disc's, named by the @disc lines at the end and read when the program is built.
; The object table's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached by the slot doubled: the WD_ macros below (SlotDoubled).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export LoadRecordInStateZero, FaceThePlayerByStateTable, StateTableHurtFlag, EnterState0FWhenFlagged
.export HitBoxByFrameTable, LoadRecordStartPieceAtPlace, CountDownThenMusicAgain, StartScriptsFromTable
.export FallThenSoundAtGround, FallToGroundAt98, CountDownThenHopTowardPlayer, StepListThenWallBounce
.export MoveXAndProbeWallBounce, CountDownThenHopAwayFromPlayer, StepListFallThenSoundAtGround
.export StepListThenTileWriteAndSpawn, WaitThenStepListWithSoundAndBounce, StepListFallThenCountLandings
.export LoadRecordLeapByNumberThenFall, FollowObject10HitBoxByFrame, MoveXAndProbeWallBounce_LB7F5

.segment "CODE"
.a8
.i8

; The word fields of an object slot (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY: two bytes a slot, the original's _LO and _HI arrays) are 16-bit
; where the original carries or stores both bytes; the WD_ macros reach ONE byte of a word (byte data) by the slot doubled, taken from the table SlotDoubled (which, unlike TXA / ASL, leaves A and C alone), in the other index
; register; that register is put back, and A, X, Y and the flags are as the original's instruction leaves them.
.macro WD_LDA field                     ; lda field,x of the doubled slot: A, N, Z; C and V kept
    phy
    ldy SlotDoubled,x
    lda field,y
    ply
    ora #$00
.endmacro
.macro WD_STA field                     ; sta: every flag kept
    php
    phy
    ldy SlotDoubled,x
    sta field,y
    ply
    plp
.endmacro

; @original LoadRecordInStateZero 70:B01E
; WHAT IT DOES: In state 0 loads the object's record; later nothing.
; HOW: A test and LoadObjectRecord.
; Entry: X object. Exit: the state's N and Z, or as LoadObjectRecord.
LoadRecordInStateZero:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
@at0:
    rts

; @original FaceThePlayerByStateTable 70:B57E
; WHAT IT DOES: Every eighth frame of OBJ_WORK_H, in the states the table at $B596 marks, the object takes the facing
; of the player's side.
; HOW: An AND, a table read by the state, SideOfPlayer, a store. The 65816 form: tables read from the disc (@disc).
; Entry: X object. Exit: as the last instruction that ran.
FaceThePlayerByStateTable:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$07
    bne @at0
    ldy OBJ_STATE,x
    lda FaceThePlayerByStateTableFacingLeft,y
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @original StateTableHurtFlag 70:B5AE
; WHAT IT DOES: Sets OBJ_2EE0 from the table at $B5D2 by the state; in the states the table at $B5E2 marks, an object
; that has taken 5 hits goes to state $0E and clears its OBJ_SUBSTATE and animation.
; HOW: Two table reads by the state, a compare, stores. The 65816 form: tables read from the disc (@disc).
; Entry: X object. Exit: as the last instruction that ran.
StateTableHurtFlag:
.a8
.i8
    ldy OBJ_STATE,x
    lda StateTableHurtFlagWorkA,y
    sta OBJ_WORK_A,x
    lda StateTableHurtFlagLimits,y
    beq @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    lda #$0E
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
@at0:
    rts

; @original EnterState0FWhenFlagged 70:B5F2
; WHAT IT DOES: When bit 7 of OBJ_HIT_STATUS is set and the state is not $0F, plays sound $B7, clears the animation
; and the speed and goes to state $0F with OBJ_SUBSTATE 0.
; HOW: Two tests, SoundCommand, stores. The 65816 form: the object's word fields by the slot doubled (WD_ macros). 16-bit: OBJ_VX, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran. The arm past the flag test ran in no
; script; the draft stops there.
EnterState0FWhenFlagged:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$0F
    beq @at0
    lda #$B7
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    stz OBJ_VX,x
    stz OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$0F
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original HitBoxByFrameTable 70:B620
; WHAT IT DOES: When OBJ_HITBOX_ON is set, sets it 2 and takes the hit box (OBJ_HITBOX_DX, OBJ_HITBOX_DY,
; OBJ_HITBOX_HALF_W, OBJ_HITBOX_HALF_H) from a four byte row of the table at $C207 picked by the frame less 1.
; HOW: A test, a subtract, two shifts, four table reads, stores. The 65816 form: tables read from the disc (@disc).
; Entry: X object. Exit: as the last instruction that ran.
HitBoxByFrameTable:
.a8
.i8
    lda OBJ_HITBOX_ON,x
    beq @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda OBJ_FRAME,x
    sec
    sbc #$01
    asl a
    asl a
    tay
    lda HitBoxByFrameTableHitboxDx,y
    sta OBJ_HITBOX_DX,x
    lda HitBoxByFrameTableHitboxDx+1,y
    sta OBJ_HITBOX_DY,x
    lda HitBoxByFrameTableHitboxDx+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda HitBoxByFrameTableHitboxDx+3,y
    sta OBJ_HITBOX_HALF_H,x
@at0:
    rts

; @original LoadRecordStartPieceAtPlace 70:B67E
; WHAT IT DOES: Loads the record, sets OBJ_WORK_D $60, clears slot $11 and starts an object of type $26 there at the
; object's place.
; HOW: LoadObjectRecord, ClearObjectInY, a tail jump into StartObjectAtPlace.
; Entry: X object. Exit: A the start's last byte, Y $11.
LoadRecordStartPieceAtPlace:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$60
    sta OBJ_WORK_D,x
    ldy #$11
    CALL VecClearObjectInY
    lda #$26
    JUMP VecStartObjectAtPlace

; @original CountDownThenMusicAgain 70:B6BD
; WHAT IT DOES: Counts OBJ_WORK_D down; at zero clears bits 3 and 4 of zField8E, plays the track again (CdPlayAgain),
; sets OBJ_WORK_I 1 and OBJ_WORK_D 1 and goes to the next state.
; HOW: A memory decrement, two RMWs of zField8E, CdPlayAgain, stores, an INC.
; Entry: X object, Y kept for the track call. Exit: as the last instruction that ran.
CountDownThenMusicAgain:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    RMB_KEEP 3, <zField8E
    RMB_KEEP 4, <zField8E
    CALL VecCdPlayAgain
    lda #$01
    sta OBJ_WORK_I,x
    lda #$01
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StartScriptsFromTable 70:B6D7
; WHAT IT DOES: Counts OBJ_WORK_D down; at zero steps OBJ_WORK_J and takes OBJ_WORK_D from the table at $B72B. Each
; frame it takes the frame and the script from the four byte row of the table at $B729 picked by OBJ_WORK_J and starts
; the script as kind 1 in slot 5; at the marker $FF it sets bit 2 of zField8E, frame $2D, the speed X $0100 and Y
; -$0600, OBJ_HITBOX_ON 2, OBJ_WORK_D $30 and goes to the next state.
; HOW: A memory decrement, table reads, StartScriptSlotKind1 between a PHX and a PLX, stores. The 65816 form: the
; object's word fields by the slot doubled (WD_ macros); tables read from the disc (@disc).
; Entry: X object. Exit: as the last instruction that ran.
StartScriptsFromTable:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    inc OBJ_WORK_J,x
    lda OBJ_WORK_J,x
    asl a
    asl a
    tay
    lda StartScriptsFromTableLimits+2,y
    sta OBJ_WORK_D,x
@at0:
    lda OBJ_WORK_J,x
    asl a
    asl a
    tay
    lda StartScriptsFromTableLimits,y
    cmp #$FF
    beq @at1
    sta OBJ_FRAME,x
    phx
    lda StartScriptsFromTableLimits+1,y
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    rts
@at1:
    lda <zField8E
    ora #$04
    sta <zField8E
    lda #$2D
    sta OBJ_FRAME,x
    lda #$01
    WD_STA OBJ_VX+1
    lda #$FA
    WD_STA OBJ_VY+1
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda #$30
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    rts

; @original FallThenSoundAtGround 70:B76E
; WHAT IT DOES: Falls (FallToGroundAt98); on landing plays sound $4A and goes to the next state.
; HOW: FallToGroundAt98, SoundCommand, an INC.
; Entry: X object, Y the probe column, C into the probe. Exit: as the last instruction that ran.
FallThenSoundAtGround:
.a8
.i8
    jsr FallToGroundAt98
    bcc @at0
    lda #$4A
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original FallToGroundAt98 70:B77C
; WHAT IT DOES: Probes the terrain below the object (request $22, probe height 4), moves it by its speed and under
; gravity; at Y low $98 or more it stops there and says yes (C 1), else no (C 0).
; HOW: ProbeTerrain, ApplyVelocity, ApplyGravity, a compare. The 65816 form: the object's word fields by the slot
; doubled (WD_ macros).
; Entry: X object, Y the probe column, C into the probe. Exit: C 1 landed, 0 not; the compare's A, N and Z.
FallToGroundAt98:
.a8
.i8
    lda #$04
    sta <SpriteFlipMask
    lda #$22
    CALL VecProbeTerrain
    CALL VecApplyVelocity
    CALL VecApplyGravity
    WD_LDA OBJ_Y
    cmp #$98
    bcc @at0
    lda #$98
    WD_STA OBJ_Y
    sec
    rts
@at0:
    clc
    rts

; @original CountDownThenHopTowardPlayer 70:B79B
; WHAT IT DOES: Runs CountDownOrPickNextTimer; when it says no (C 0) runs StepListThenWallBounce, copies the facing to
; OBJ_WORK_F and, when the player is within $28 in X, goes to state 6.
; HOW: Two calls, DistanceXToPlayer, a compare, a store.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
CountDownThenHopTowardPlayer:
.a8
.i8
    CALL CountDownOrPickNextTimer
    bcs @at0
    jsr StepListThenWallBounce
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_F,x
    CALL VecDistanceXToPlayer
    cmp #$28
    bcs @at0
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original StepListThenWallBounce 70:B7B6
; WHAT IT DOES: Steps the animation list at $B7F8; when the graphic changes it sets the X speed from the table at
; $B805 by OBJ_WORK_F and goes on to MoveXAndProbeWallBounce; otherwise says no (C 0).
; HOW: StepObjectFrames, a table read, a store, a fall into the next routine. The 65816 form: the object's word fields.
; by the slot doubled (WD_ macros); animation lists are tables of this file, their pointers native addresses; tables
; read from the disc (@disc). 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object, Y kept unless the step sets it. Exit: C 1 bounced, 0 not.
StepListThenWallBounce:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_17_B7F8)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bcc MoveXAndProbeWallBounce_LB7F5
    ldy OBJ_WORK_F,x
    lda StepListThenWallBounceVxHi,y
    WD_STA OBJ_VX+1

; @original MoveXAndProbeWallBounce 70:B7CC
; WHAT IT DOES: Moves the object along X, probes the walls on the side it moves to (request 2, probe height 4) and,
; when the probe's attribute bytes at $26F3 and $26F4 for that side show bit 1, reverses the speed and moves again and
; says yes (C 1); otherwise no (C 0).
; HOW: ApplyVelocityX, ProbeTerrain, two ROLs, a table read, NegateVelocityX, ApplyVelocityX. The bytes at $26F3 and
; $26F4 keep their address form until they have names. The 65816 form: the object's word fields by the slot doubled
; (WD_ macros).
; Entry: X object, Y the probe column, C into the move. Exit: C 1 bounced, 0 not. The bounce ran in no script; the
; draft stops there.
MoveXAndProbeWallBounce:
.a8
.i8
    CALL VecApplyVelocityX
    lda #$04
    sta <SpriteFlipMask
    lda #$02
    CALL VecProbeTerrain
    WD_LDA OBJ_VX+1
    rol a
    rol a
    and #$01
    eor #$01
    asl a
    tay
    lda TileHit,y
    ora TileHit+1,y
    and #$02
    beq MoveXAndProbeWallBounce_LB7F5
    CALL VecNegateVelocityX
    CALL VecApplyVelocityX
    sec
    rts
MoveXAndProbeWallBounce_LB7F5:
    clc
    rts

; @original CountDownThenHopAwayFromPlayer 70:B834
; WHAT IT DOES: Runs CountDownOrPickNextTimer; when it says no (C 0) runs StepListThenWallBounce, sets OBJ_WORK_F to
; the opposite of the facing and, when the player is $40 or more away in X, goes to state 5.
; HOW: Two calls, DistanceXToPlayer, a compare, stores.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
CountDownThenHopAwayFromPlayer:
.a8
.i8
    CALL CountDownOrPickNextTimer
    bcs @at0
    jsr StepListThenWallBounce
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_F,x
    CALL VecDistanceXToPlayer
    cmp #$40
    bcc @at0
    lda #$05
    sta OBJ_STATE,x
@at0:
    rts

; @original StepListFallThenSoundAtGround 70:B95F
; WHAT IT DOES: Steps the animation list at $B97D and falls (FallToGroundAt98); on landing plays sound $4A, sets
; OBJ_WORK_E $28 and goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, FallToGroundAt98, SoundCommand, stores, an INC. The 65816 form: animation lists are tables of.
; this file, their pointers native addresses. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListFallThenSoundAtGround:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_17_B97D)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    jsr FallToGroundAt98
    bcc @at0
    lda #$4A
    CALL VecSoundCommand
    lda #$28
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepListThenTileWriteAndSpawn 70:BB04
; WHAT IT DOES: Steps the animation list at $BB1F; when it ends goes to state 5; when the graphic changes runs
; SoundAndTileWriteAtFrame24 and SoundAndSpawnFiveAtFrame27.
; HOW: StepObjectFrames, two calls, the second a tail jump. The 65816 form: animation lists are tables of this file,.
; their pointers native addresses. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListThenTileWriteAndSpawn:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_17_BB1F)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    CALL SoundAndTileWriteAtFrame24
    JUMP SoundAndSpawnFiveAtFrame27
@at0:
    lda #$05
    sta OBJ_STATE,x
@at1:
    rts

; @original WaitThenStepListWithSoundAndBounce 70:BBB8
; WHAT IT DOES: In OBJ_SUBSTATE 0 goes to state 9 when the player is $58 or more away in X, and on to the next
; OBJ_SUBSTATE. Later it steps the animation list at $BC00: when it ends it clears the animation and goes to state 5;
; at frame $12 it plays sound $2C, sets the X speed from the table at $BC07 by its facing and goes on to
; MoveXAndProbeWallBounce.
; HOW: DistanceXToPlayer, StepObjectFrames, SoundCommand, a table read, a tail jump. The 65816 form: the object's word.
; fields by the slot doubled (WD_ macros); animation lists are tables of this file, their pointers native addresses;
; tables read from the disc (@disc). 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
WaitThenStepListWithSoundAndBounce:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    CALL VecDistanceXToPlayer
    cmp #$58
    bcc @at1
    lda #$09
    sta OBJ_STATE,x
@at1:
    inc OBJ_SUBSTATE,x
    rts
@at0:
    rep #$20
.a16
    lda #.loword(AnimList_17_BC00)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at2
    bcc @LBBFF
    lda OBJ_FRAME,x
    cmp #$12
    bne @LBBFF
    lda #$2C
    CALL VecSoundCommand
    ldy OBJ_FACING_LEFT,x
    lda WaitThenStepListWithSoundAndBounceVxHi,y
    WD_STA OBJ_VX+1
    jmp MoveXAndProbeWallBounce
@at2:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
@LBBFF:
    rts

; @original StepListFallThenCountLandings 70:BC6F
; WHAT IT DOES: Steps the animation list at $BC9B and falls (FallToGroundAt98); on landing clears the animation, goes
; to state 6, halves OBJ_WORK_D and counts OBJ_WORK_L up; at 3 clears OBJ_WORK_D.
; HOW: StepObjectFrames, FallToGroundAt98, an LSR and an INC in memory, a compare. The 65816 form: animation lists are.
; tables of this file, their pointers native addresses. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran. Clearing OBJ_WORK_D ran in
; no script; the draft stops there.
StepListFallThenCountLandings:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_17_BC9B)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    jsr FallToGroundAt98
    bcc @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$06
    sta OBJ_STATE,x
    lsr OBJ_WORK_D,x
    inc OBJ_WORK_L,x
    lda OBJ_WORK_L,x
    cmp #$03
    bcc @at0
    stz OBJ_WORK_D,x
@at0:
    rts

; @original LoadRecordLeapByNumberThenFall 70:BF55
; WHAT IT DOES: In state 0 loads the record, gives it the X speed from the table at $BF9B by its facing and the Y
; speed high $E0, moves it once and sets the speed from a four byte row of the table at $BF9D by OBJ_WORK_D; facing
; left reverses the X speed. Later it falls (ApplyGravityUnlimited) and moves.
; HOW: LoadObjectRecord, ApplyVelocity, table reads, NegateVelocityX, ApplyGravityUnlimited. The 65816 form: the
; object's word fields by the slot doubled (WD_ macros); tables read from the disc (@disc). 16-bit: LoadRecordLeapByNumberThenFallVxHi, OBJ_VX, LoadRecordLeapByNumberThenFallVyLo, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last instruction that ran. Reversing the speed ran in no script; the draft stops
; there.
LoadRecordLeapByNumberThenFall:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    lda LoadRecordLeapByNumberThenFallVxHi,y
    WD_STA OBJ_VX+1
    lda #$E0
    WD_STA OBJ_VY+1
    CALL VecApplyVelocity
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
    lda LoadRecordLeapByNumberThenFallVxHi+2,y
    sta OBJ_VX,x
    lda LoadRecordLeapByNumberThenFallVyLo,y
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda OBJ_FACING_LEFT,x
    beq @at1
    CALL VecNegateVelocityX
@at1:
    rts
@at0:
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original FollowObject10HitBoxByFrame 70:BFB1
; WHAT IT DOES: Counts OBJ_WORK_D up. In state 0 loads the record. Later, when OBJ_WORK_I of slot $10 is 0 it clears
; its hit box width and height; otherwise it takes the place and facing of slot $10 and the hit box from a four byte
; row of the table at $C33B by slot $10's frame; a slot $10 that is not kind $24 clears the object.
; HOW: LoadObjectRecord, CopyObjectPlaceBack, table reads, stores, a tail jump into ClearObject. The 65816 form:
; tables read from the disc (@disc).
; Entry: X object. Exit: as the last instruction that ran. Clearing the object ran in no script; the draft stops
; there.
FollowObject10HitBoxByFrame:
.a8
.i8
    inc OBJ_WORK_D,x
    lda OBJ_STATE,x
    bne @LBFBC
    JUMP VecLoadObjectRecord
@LBFBC:
    lda OBJ_WORK_I+16
    bne @at0
    stz OBJ_HITBOX_HALF_W,x
    stz OBJ_HITBOX_HALF_H,x
    rts
@at0:
    ldy #$10
    CALL VecCopyObjectPlaceBack
    lda OBJ_FRAME+16
    sec
    sbc #$01
    asl a
    asl a
    tay
    lda FollowObject10HitBoxByFrameHitboxDx,y
    sta OBJ_HITBOX_DX,x
    lda FollowObject10HitBoxByFrameHitboxDx+1,y
    sta OBJ_HITBOX_DY,x
    lda FollowObject10HitBoxByFrameHitboxDx+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda FollowObject10HitBoxByFrameHitboxDx+3,y
    sta OBJ_HITBOX_HALF_H,x
    lda OBJ_FACING_LEFT+16
    sta OBJ_FACING_LEFT,x
    lda OBJ_KIND+16
    cmp #$24
    beq @LBFFE
    JUMP VecClearObject
@LBFFE:
    rts

; ---- The disc's tables this file reads (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 23
; @disc bytes FaceThePlayerByStateTableFacingLeft 70:B596 24
; @disc bytes StateTableHurtFlagWorkA 70:B5D2 16
; @disc bytes StateTableHurtFlagLimits 70:B5E2 16
; @disc bytes HitBoxByFrameTableHitboxDx 71:C207 308
; @disc bytes StartScriptsFromTableLimits 70:B729 69
; @disc bytes StepListThenWallBounceVxHi 70:B805 2
; @disc bytes WaitThenStepListWithSoundAndBounceVxHi 70:BC07 2
; @disc bytes LoadRecordLeapByNumberThenFallVxHi 70:BF9B 22
; @disc bytes LoadRecordLeapByNumberThenFallVyLo 70:BF9F 18
; @disc bytes FollowObject10HitBoxByFrameHitboxDx 71:C33B 1024
; @disc bytes AnimList_17_B7F8 70:B7F8 13
; @disc bytes AnimList_17_B97D 70:B97D 13
; @disc bytes AnimList_17_BB1F 70:BB1F 23
; @disc bytes AnimList_17_BC00 70:BC00 7
; @disc bytes AnimList_17_BC9B 70:BC9B 7

; Twice the slot, for the word fields of the object table (the WD_ macros).
SlotDoubled:
    .byte $00,$02,$04,$06,$08,$0A,$0C,$0E,$10,$12,$14,$16,$18,$1A,$1C,$1E
    .byte $20,$22,$24,$26,$28,$2A,$2C,$2E,$30,$32,$34,$36,$38,$3A,$3C,$3E
    .byte $40,$42,$44,$46,$48,$4A,$4C,$4E,$50,$52,$54,$56,$58,$5A,$5C,$5E
    .byte $60,$62,$64,$66,$68,$6A,$6C,$6E,$70,$72,$74,$76,$78,$7A,$7C,$7E
    .byte $80,$82,$84,$86,$88,$8A,$8C,$8E,$90,$92,$94,$96,$98,$9A,$9C,$9E
    .byte $A0,$A2,$A4,$A6,$A8,$AA,$AC,$AE
