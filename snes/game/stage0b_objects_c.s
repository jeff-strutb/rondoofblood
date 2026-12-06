; asm/rondo/object/stage0b_objects_c.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md; house style:
; snes/game/object_loop.s and player_input.s. The words of a slot (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached with the
; slot doubled in an index register: as 16-bit words where the original carries across their two bytes, as single bytes
; where it uses one byte on its own (slot.inc, batch1.inc).
; The tables the routines read are the disc's own bytes (the @disc lines); pointers in them, and the animation
; lists the routines hand to StepObjectFrames (zTemp10-11), are the SNES's own addresses of copies in this file.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export SetUpStageScrollTwice116E, RunThrowerByState1171, WaitThenThrowByArg1171, ThrowByArg1171
.export RunLeaperByState1171, FallAnimated1171, RunLeaperInBank4_117A, RunThrowerInBank4_117A
.export HalveSpeeds117B, ClampSpeedX117B, CapRiseSpeed117B, OrbitStepBack117C
.export OrbitStepForward117C, ToState3WhenOffFloor117C, StepAlongXUntilWorkE117C, PickNextMoveByRandom117C
.export BounceTwiceOnLanding117C, SlowSlideThenState3_117C, WalkForwardUntilNear117C, StopAtEdgeOrWall117C
.export WalkBackUntilFar117C, FrameByWorkDThenFall117D, FallThenBecomeKind9B117D, BlinkWorkDFrameThenClear117D
.export ActByStateHoldingKind33_117D, HitBoxWidthByFrame117D, LandThenStateOn117D, WalkForwardUntilNear117D
.export WaitThenStepPattern117D, WalkBackUntilFar117D, PlayC684AndStartKind32_117D, ToState3_117D
.export StartKind32AtStep5_117D, PlayC6C8AndStartKind32_117D, PlayC6E6AndStartKind32_117D, PlayC725MovingAlongX117D
.export LeapByNextFacing117E, FallUnlimited117E, CountFaceBreakAndAct117E, BreakWhenDead117E
.export JumpByState117E, SlowToPlayer117E, State4Or7ByPlayerNear117E, State8WhenWorkFEnds117E
.export ShedKind9CThenClear117E, StartKind9CByIndex117E, CrossScreenOnWave117E, StartFromRecord117F
.export ActByStateThenHoldPrevious117F, State5WhenDead117F, HoldPreviousWhileHealth17_117F, LockScrollAtScreen3_117F
.export PlayD6D2ShedKind9E117F, StartKind9EOnCount117F, StartOffsetByFacing117F, PlayD7B2HitBoxByFrame117F
.export LeapByFacing117F, FallUnderGravity1180, FrameByStartArg1180

.segment "CODE"
.a8
.i8

; --- helpers of this file -------------------------------------------------------------------------------------------

; ZERO_FILL dest, count: clears count bytes (1 to 255) at dest; A, X, Y and every flag kept (the original's TAI block
; clear from the kernel's table of zeros).
.macro ZERO_FILL dest, count
    php
    phx
    ldx #count
:   stz dest-1,x
    dex
    bne :-
    plx
    plp
.endmacro

; @disc load stage 11

; @original SetUpStageScrollTwice116E 6B:88FB
; WHAT IT DOES: Keeps the camera's X (ScrollXHiScreen and ScrollXLo) in zBiosAl-Ah, clears the scroll state, the
; column blocks and the player's sprite flip, loads the section's entry (zField8E kept), maps overlay bank 7 and
; runs StageSetUpScroll; when the table gives 1 for zRasterEffect, clears and loads again and runs
; StageSetUpScrollByEffect; then clears the scroll state once more and falls into LoadStageEntryS (Stage 0B's
; overlay).
; HOW: TAI block clears from KernelZeros, LoadStageEntryS between a PHA and PLA of zField8E, MapOverlayBank7,
; StageSetUpScroll, a table read by zRasterEffect, StageSetUpScrollByEffect.
; Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
; @disc bytes SetUpStageScrollTwice116EEffects 6B:88CE 30
SetUpStageScrollTwice116E:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    ZERO_FILL ScrollXFrac, $30
    ZERO_FILL ScrollColumnBlocks, $88
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    CALL LoadStageEntryS
    pla
    sta <zField8E
    CALL MapOverlayBank7
    CALL StageSetUpScroll
    ldy <zRasterEffect
    lda SetUpStageScrollTwice116EEffects,y
    beq @at0
    ZERO_FILL ScrollXFrac, $30
    ZERO_FILL ScrollColumnBlocks, $88
    lda <zField8E
    pha
    CALL LoadStageEntryS
    pla
    sta <zField8E
    CALL StageSetUpScrollByEffect
@at0:
    ZERO_FILL ScrollXFrac, $30
    ZERO_FILL ScrollColumnBlocks, $88
    JUMP LoadStageEntryS    ; the original falls into it

; @original RunThrowerByState1171 6C:9110
; WHAT IT DOES: In state 0 loads the object's record (LoadObjectRecordFromTable) and, for start argument 0, starts
; two pieces (StartPieceInSlotsFrom28 for 0 and 1); otherwise runs WaitThenThrowByArg1171 (Stage 0B's bank-four
; program).
; HOW: A test of OBJ_STATE and a loop with Y kept on the stack.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RunThrowerByState1171:
.a8
.i8
    lda OBJ_STATE,x
    beq @at0
    jmp WaitThenThrowByArg1171
@at0:
    CALL LoadObjectRecordFromTable
    lda OBJ_START_ARG,x
    bne @at1
    CLY_KEEP
@at2:
    phy
    CALL StartPieceInSlotsFrom28
    ply
    iny
    cpy #$02
    bcc @at2
@at1:
    rts

; @original WaitThenThrowByArg1171 6C:9199
; WHAT IT DOES: Does nothing while slot $54 has frame 4. Counts the 16-bit OBJ_WORK_D:OBJ_WORK_E down to 0; at 0
; runs the routine the table gives for the start argument (Stage 0B's bank-four program).
; HOW: A 16-bit SBC and a jump table through zTemp00-01. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc code WaitThenThrowByArg1171Jumps 6C:91CC 5 pick=91D6:StartPieceInSlotsFrom28,920C:SpawnType2AThenRestartTimer,922A:ThrowByArg1171
WaitThenThrowByArg1171:
.a8
.i8
    lda OBJ_FACING_LEFT-4
    cmp #$04
    beq @at0
    lda OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    beq @at1
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
@at0:
    rts
@at1:
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
    .a16
    lda WaitThenThrowByArg1171Jumps,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original ThrowByArg1171 6C:922A
; WHAT IT DOES: With a slot from $30 free (FindFreeSlotFrom30), starts a kind $38 object in it at this place, gives
; it the start argument less 2 and reloads OBJ_WORK_E with a random 0 to $7F plus the table's byte for that value
; (Stage 0B's bank-four program).
; HOW: StartObjectAtPlace, NextRandom and a table read.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes ThrowByArg1171Waits 6C:924B 2
ThrowByArg1171:
.a8
.i8
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$38
    CALL VecStartObjectAtPlace
    lda OBJ_START_ARG,x
    sec
    sbc #$02
    sta OBJ_START_ARG,y
    tay
    CALL VecNextRandom
    and #$7F
    clc
    adc ThrowByArg1171Waits,y
    sta OBJ_WORK_E,x
@at0:
    rts

; @original RunLeaperByState1171 6C:924D
; WHAT IT DOES: Checks the hit (KnockedUpWhenHitB) and runs the routine the table gives for the state (Stage 0B's
; bank-four program).
; HOW: A JSR and a jump table through zTemp00-01. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc code RunLeaperByState1171Jumps 6C:9262 3 pick=9299:StartAtRandomSpeedAndHeight,92E0:SwingOnCosineThenLeapAtPlayer,936F:FallAnimated1171
RunLeaperByState1171:
.a8
.i8
    CALL KnockedUpWhenHitB
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda RunLeaperByState1171Jumps,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @disc bytes AnimList_9346 6C:9346 9
; @original FallAnimated1171 6C:936F
; WHAT IT DOES: Steps the frame list at $9346, lands or breaks (LandOnRowThenDebris117C), adds $20/256 to the Y
; speed and moves (Stage 0B's bank-four program).
; HOW: OBJ_VY gets $20 added as one 16-bit add (C and flags are read by no caller); Y kept (SLOT2/YKEEP); the list pointer is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallAnimated1171:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_9346)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL LandOnRowThenDebris117C
    SLOT2
    rep #$20
    .a16
    clc
    lda OBJ_VY,y
    adc #$0020
    sta OBJ_VY,y
    sep #$20
    .a8
    YKEEP
    JUMP VecApplyVelocity

; @original RunLeaperInBank4_117A 70:ABF8
; WHAT IT DOES: Maps the bank four above zMmuBase at $8000, runs the stage's bank-four routine
; RunLeaperByState1171, and maps bank three above zMmuBase back (Stage 0B's overlay).
; HOW: TAM #$10 around a JSR.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RunLeaperInBank4_117A:
.a8
.i8
    CALL RunLeaperInBank4_117AMapBank
    jsr RunLeaperByState1171
    JUMP MapBankThreeBack117A

; @original MapBankThreeBack117A 70:AC02
; WHAT IT DOES: Maps the bank three above zMmuBase back at $8000: the end of RunLeaperInBank4_117A and
; RunThrowerInBank4_117A (Stage 0B's overlay).
; HOW: LDA, ADC, TAM #$10.
; Entry: none. Exit: bank three above zRamBaseBank back in MPR4; X kept.
; (not converted: puts bank 3 (above zRamBaseBank) back at $8000 after the sta...; see hw/stage0b_objects_c.txt)

; @original RunThrowerInBank4_117A 70:AC0A
; WHAT IT DOES: Maps the bank four above zMmuBase at $8000, runs RunThrowerByState1171 and goes on into
; RunLeaperInBank4_117A's end, which maps bank three above zMmuBase back (Stage 0B's overlay).
; HOW: TAM #$10, a JSR and a branch to $AC02.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RunThrowerInBank4_117A:
.a8
.i8
    CALL RunThrowerInBank4_117AMapBank
    jsr RunThrowerByState1171
    JUMP MapBankThreeBack117A

; @original HalveSpeeds117B 70:B722
; WHAT IT DOES: Halves the signed X and Y speeds (Stage 0B's overlay).
; HOW: OBJ_VX and OBJ_VY are halved with the sign kept as 16-bit arithmetic shifts right (cmp #$8000 / ror a).
; Entry: X the object. Exit: nothing a caller reads (TurnAround117B, FlyTillLevel117C).
HalveSpeeds117B:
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

; @original ClampSpeedX117B 70:B7CC
; WHAT IT DOES: Keeps the X speed within -2 to 2 pixels: a high byte of 2 or more becomes 2, a negative one below
; $FE becomes $FE, and then the low byte is cleared (Stage 0B's overlay).
; HOW: OBJ_VX's high byte is compared by its sign and size (byte data); the clamped speed ($0200 or $FE00) is one 16-bit store.
; Entry: X the object. Exit: nothing a caller reads (SwoopAndClimb117B).
ClampSpeedX117B:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_VX+1,y
    bmi @at0
    cmp #$02
    bcc @at1
    rep #$20
    .a16
    lda #$0200
    sta OBJ_VX,y
    sep #$20
    .a8
@at1:
    rts
@at0:
    cmp #$FE
    bcs @at1
    rep #$20
    .a16
    lda #$FE00
    sta OBJ_VX,y
    sep #$20
    .a8
    rts

; @original CapRiseSpeed117B 70:B7F1
; WHAT IT DOES: When OBJ_VY_HI is below $FE as an unsigned byte, sets the Y speed to $FD00 (Stage 0B's overlay).
; HOW: OBJ_VY's high byte is compared (byte data); the capped speed $FD00 is one 16-bit store.
; Entry: X the object. Exit: nothing a caller reads (SwoopAndClimb117B).
CapRiseSpeed117B:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_VY+1,y
    cmp #$FE
    bcs @at0
    rep #$20
    .a16
    lda #$FD00
    sta OBJ_VY,y
    sep #$20
    .a8
@at0:
    rts

; @original OrbitStepBack117C 70:B90A
; WHAT IT DOES: Moves the object 1 pixel at angle OBJ_WORK_F and turns the angle back by 4; when it reaches $E0 it
; starts again at $40 and the state steps on (Stage 0B's overlay).
; HOW: The speed word $0100 is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
OrbitStepBack117C:
.a8
.i8
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_F,x
    sec
    sbc #$04
    sta OBJ_WORK_F,x
    cmp #$E0
    bne @at0
    lda #$40
    sta OBJ_WORK_F,x
    inc OBJ_STATE,x
@at0:
    rts

; @original OrbitStepForward117C 70:B92F
; WHAT IT DOES: Moves the object 1 pixel at angle OBJ_WORK_F and turns the angle on by 4; when it reaches $A0 it
; starts again at $40 and the state steps back (Stage 0B's overlay).
; HOW: The speed word $0100 is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
OrbitStepForward117C:
.a8
.i8
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_F,x
    clc
    adc #$04
    sta OBJ_WORK_F,x
    cmp #$A0
    bne @at0
    lda #$40
    sta OBJ_WORK_F,x
    dec OBJ_STATE,x
@at0:
    rts

; @original ToState3WhenOffFloor117C 70:BC50
; WHAT IT DOES: Probes the terrain with height 8 (floor and walls, lifted out and pushed out); with no floor under
; it stops the object dead and puts it in state 3, then falls into NoOpStateA (Stage 0B's overlay).
; HOW: OBJ_VX and OBJ_VY are cleared as 16-bit stores.
; Entry: X the object; Y and C as the caller left them (ProbeTerrain takes them). Exit: X kept; no caller reads more
; (it ends an object's handler).
ToState3WhenOffFloor117C:
.a8
.i8
    lda #$08
    sta <SpriteFlipMask
    lda #$2B
    CALL VecProbeTerrain
    and #$01
    beq @s1
    rts
@s1:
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
    lda #$03
    sta OBJ_STATE,x
    JUMP NoOpStateA    ; the original falls into it

; @original StepAlongXUntilWorkE117C 70:BC6F
; WHAT IT DOES: Plays the frame list at $BC47 and counts OBJ_WORK_E down; at 0 runs PickNextMoveByRandom117C;
; otherwise moves along X by the speed its facing gives and checks the floor (ToState3WhenOffFloor117C) (Stage 0B's
; overlay).
; HOW: The list pointer is one 16-bit store; OBJ_VX is one 16-bit copy from the table (X holds the doubled slot, restored).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes StepAlongXUntilWorkE117CSpeeds 70:BC96 4
StepAlongXUntilWorkE117C:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_70_BC47)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    beq PickNextMoveByRandom117C
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StepAlongXUntilWorkE117CSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocityX
    jmp ToState3WhenOffFloor117C

; @original PickNextMoveByRandom117C 70:BC9A
; WHAT IT DOES: Sets OBJ_FACING_LEFT from SideOfPlayer's bit 0, stops along X and picks by a random number: state
; 6; state 4, substate 0; or a Y speed of -2, hit box half sizes $16 by 8, frame $16, OBJ_WORK_K 0 and state 7,
; substate 0, falling into SetXSpeedFromFacing (Stage 0B's overlay).
; HOW: OBJ_VX is cleared and OBJ_VY = $FE00 stored as 16-bit stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes PickNextMoveByRandom117CChoices 70:BCFF 16
PickNextMoveByRandom117C:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
    .a8
    CALL VecNextRandom
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda PickNextMoveByRandom117CChoices,y
    beq @at0
    dec a
    beq @at1
    bra @at2
@at0:
    lda #$06
    sta OBJ_STATE,x
    rts
@at1:
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at2:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FE00
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$16
    sta OBJ_HITBOX_HALF_W,x
    lda #$08
    sta OBJ_HITBOX_HALF_H,x
    lda #$16
    sta OBJ_FRAME,x
    stz OBJ_WORK_K,x
    lda #$07
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    JUMP SetXSpeedFromFacing    ; the original falls into it

; @original BounceTwiceOnLanding117C 70:BD48
; WHAT IT DOES: In substate 0 falls and stops dead on landing with probe height $0A; on landing sets the X speed by
; its facing (SetXSpeedFromFacing) and, for its first two landings, gives it the Y speed the table gives by
; OBJ_WORK_K; after that steps the substate on. In any other substate runs SlowSlideThenState3_117C (Stage 0B's
; overlay).
; HOW: OBJ_VY is one 16-bit copy from the table (X holds the doubled slot, restored).
; Entry: X the object; Y and C as the caller left them (StopOnLanding takes them). Exit: X kept; no caller reads more
; @disc bytes BounceTwiceOnLanding117CSpeeds 70:BD77 4
BounceTwiceOnLanding117C:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne SlowSlideThenState3_117C
    lda #$0A
    CALL VecStopOnLanding
    bcc @at0
    CALL SetXSpeedFromFacing
    lda OBJ_WORK_K,x
    cmp #$02
    bcs @at1
    lda OBJ_WORK_K,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda BounceTwiceOnLanding117CSpeeds,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_WORK_K,x
@at0:
    rts
@at1:
    inc OBJ_SUBSTATE,x
    rts

; @original SlowSlideThenState3_117C 70:BD7B
; WHAT IT DOES: Adds the step its facing gives to the X speed; while the speed is not 0 moves and lands with probe
; height $0A, and once off the floor stops dead in state 3, substate 0. When the speed reaches 0 or it meets a
; wall, restarts its animation, stops along X, gets Y speed -3, hit box half sizes $0C by $10 and state 3 (Stage
; 0B's overlay).
; HOW: OBJ_VX gets the table's step added as one 16-bit add and the sum is tested for zero as the word (X holds the doubled slot until the branch, restored on each side); OBJ_VX, OBJ_VY are 16-bit stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes SlowSlideThenState3_117CSteps 70:BDDD 4
SlowSlideThenState3_117C:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    clc
    lda OBJ_VX,x
    adc SlowSlideThenState3_117CSteps,y
    sta OBJ_VX,x
    sep #$20
    .a8
    beq @zero
    plx
    lda #$0A
    CALL VecMoveAndLand
    bcs @at0
    and #$01
    beq @at1
    rts
@zero:
    plx
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    lda #$FD00
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$0C
    sta OBJ_HITBOX_HALF_W,x
    lda #$10
    sta OBJ_HITBOX_HALF_H,x
    lda #$03
    sta OBJ_STATE,x
    rts
@at1:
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
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original WalkForwardUntilNear117C 70:BF21
; WHAT IT DOES: Walks with the lists at offset 0 (WalkWhileFrameChangesD), sets OBJ_WORK_E to its facing, goes to
; state 3 once the player is less than $4C away along X, and checks the ground (StopAtEdgeOrWall117C) (Stage 0B's
; overlay).
; HOW: CLY and a call, a store, DistanceXToPlayer and a compare, a jump.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WalkForwardUntilNear117C:
.a8
.i8
    CLY_KEEP
    CALL WalkWhileFrameChangesD
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$4C
    bcs @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    jmp StopAtEdgeOrWall117C

; @original StopAtEdgeOrWall117C 70:BF75
; WHAT IT DOES: Probes the floor with height $0C: unless all three columns under it are floor, and then the walls
; with height $0C: if the side OBJ_WORK_E picks has a wall bit, restarts its animation in state 4, substate 0.
; Otherwise counts OBJ_WORK_D down and at 0 restarts its animation in state 5, substate 0, falling into NoOpStateB
; (Stage 0B's overlay).
; HOW: ProbeTerrain with request 9 and an AND of TileHit's first three bytes, ProbeTerrain with request $22 and an
; ORA of two TileHit bytes by twice OBJ_WORK_E, DEC.
; Entry: X the object; Y and C as the caller left them (ProbeTerrain takes them). Exit: X kept; no caller reads more
; (it ends an object's handler).
StopAtEdgeOrWall117C:
.a8
.i8
    lda #$0C
    sta <SpriteFlipMask
    lda #$09
    CALL VecProbeTerrain
    lda TileHit
    and TileDepthX-3
    and TileDepthX-2
    and #$01
    beq @at0
    lda #$0C
    sta <SpriteFlipMask
    lda #$22
    CALL VecProbeTerrain
    lda OBJ_WORK_E,x
    asl a
    tay
    lda TileHit,y
    ora TileDepthX-3,y
    and #$02
    beq @at1
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at1:
    dec OBJ_WORK_D,x
    beq @s2
    rts
@s2:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    JUMP NoOpStateB    ; the original falls into it

; @original WalkBackUntilFar117C 70:BFC6
; WHAT IT DOES: Walks with the lists at offset 2 (WalkWhileFrameChangesD), sets OBJ_WORK_E to its facing flipped,
; goes to state 2 once the player is $6C or more away along X, and checks the ground (StopAtEdgeOrWall117C) (Stage
; 0B's overlay).
; HOW: LDY #2 and a call, an EOR and a store, DistanceXToPlayer and a compare, a jump.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WalkBackUntilFar117C:
.a8
.i8
    ldy #$02
    CALL WalkWhileFrameChangesD
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$6C
    bcc @at0
    lda #$02
    sta OBJ_STATE,x
@at0:
    jmp StopAtEdgeOrWall117C

; @original FrameByWorkDThenFall117D 71:C33E
; WHAT IT DOES: In state 0 starts the object from its record with the frame the table gives by OBJ_WORK_D, its X
; speed turned round when it is left of the player; in any other state runs FallThenBecomeKind9B117D (Stage 0B's
; overlay).
; HOW: LoadObjectRecord, a table read, SideOfPlayer, NegateVelocityX.
; Entry: X the object; Y as the caller left it. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes FrameByWorkDThenFall117DFrames 71:C35A 5
FrameByWorkDThenFall117D:
.a8
.i8
    lda OBJ_STATE,x
    bne FallThenBecomeKind9B117D
    CALL VecLoadObjectRecord
    ldy OBJ_WORK_D,x
    lda FrameByWorkDThenFall117DFrames,y
    sta OBJ_FRAME,x
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original FallThenBecomeKind9B117D 71:C35F
; WHAT IT DOES: Counts OBJ_WORK_E down; at 0 turns the object into kind $9B in state 0; otherwise runs
; LandOnRowThenDebris117C and falls under gravity (Stage 0B's overlay).
; HOW: DEC, stores, a call, ApplyGravity and ApplyVelocity.
; Entry: X the object; Y as the caller left it (the landing's debris saves it). Exit: X kept; no caller reads more
; (it ends an object's handler).
FallThenBecomeKind9B117D:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
@at0:
    CALL LandOnRowThenDebris117C
    CALL VecApplyGravity
    JUMP VecApplyVelocity

; @original BlinkWorkDFrameThenClear117D 71:C376
; WHAT IT DOES: In state 0 starts the object from its record with OBJ_WORK_E $10; after that counts OBJ_WORK_E down
; and clears the object at 0, otherwise shows frame 0, or frame OBJ_WORK_D on every fourth count (Stage 0B's
; overlay).
; HOW: LoadObjectRecord, DEC, ClearObject, an AND of the count.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BlinkWorkDFrameThenClear117D:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$10
    sta OBJ_WORK_E,x
    rts
@at0:
    dec OBJ_WORK_E,x
    bne @at1
    JUMP VecClearObject
@at1:
    stz OBJ_FRAME,x
    lda OBJ_WORK_E,x
    and #$03
    bne @at2
    lda OBJ_WORK_D,x
    sta OBJ_FRAME,x
@at2:
    rts

; @original ActByStateHoldingKind33_117D 71:C444
; WHAT IT DOES: Counts OBJ_WORK_G up, faces the player in some states (FacePlayerInStates117D_496), handles a hit
; (KnockedLoose117D), sets its hit box width (HitBoxWidthByFrame117D) and runs its state's routine
; (JumpByStateTable117D4F7); then, while the slot before it holds kind $33 in state 0 or 1, puts that slot at its
; place with its facing and moves it once by the X and Y speed high bytes the table gives by its frame less $42, X
; turned round when facing left (Stage 0B's overlay).
; HOW: INC, four calls, compares of the slot before, CopyObjectPlace, a table read by twice the frame less $42, an
; 8-bit negate, ApplyVelocity with X and Y swapped. The speed high bytes alone are stored and negated (byte data), the slot before doubled in X for the stores and Y kept.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes ActByStateHoldingKind33_117DOffsets 71:C95B 48
ActByStateHoldingKind33_117D:
.a8
.i8
    inc OBJ_WORK_G,x
    CALL FacePlayerInStates117D_496
    CALL KnockedLoose117D
    jsr HitBoxWidthByFrame117D
    CALL JumpByStateTable117D4F7
    lda OBJ_KIND-1,x
    cmp #$33
    bne @at0
    lda OBJ_STATE-1,x
    cmp #$02
    bcs @at0
    txa
    tay
    dey
    CALL VecCopyObjectPlace
    stx <zClimbStepBefore
    lda OBJ_FRAME,x
    sec
    sbc #$42
    asl a
    tax
    lda ActByStateHoldingKind33_117DOffsets+1,x
    xba
    lda ActByStateHoldingKind33_117DOffsets,x
    phy
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    xba
    sta OBJ_VY+1,x
    ply
    ldx <zClimbStepBefore
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT-1,x
    beq @at1
    phy
    tya
    asl a
    tay
    lda OBJ_VX+1,y
    eor #$FF
    inc a
    sta OBJ_VX+1,y
    ply
@at1:
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
@at0:
    rts

; @original HitBoxWidthByFrame117D 71:C4E5
; WHAT IT DOES: Sets the object's hit box half width to 8, or to $13 at frame $53 (Stage 0B's overlay).
; HOW: Stores and a compare.
; Entry: X the object. Exit: nothing its caller reads.
HitBoxWidthByFrame117D:
.a8
.i8
    lda #$08
    sta OBJ_HITBOX_HALF_W,x
    lda OBJ_FRAME,x
    cmp #$53
    bne @at0
    lda #$13
    sta OBJ_HITBOX_HALF_W,x
@at0:
    rts

; @original LandThenStateOn117D 71:C53D
; WHAT IT DOES: Falls and stops dead on landing with probe height 6; on landing steps the state on (Stage 0B's
; overlay).
; HOW: StopOnLanding and INC.
; Entry: X the object; Y and C as the caller left them (StopOnLanding takes them). Exit: X kept; no caller reads more
; (it ends an object's handler).
LandThenStateOn117D:
.a8
.i8
    lda #$06
    CALL VecStopOnLanding
    bcc @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original WalkForwardUntilNear117D 71:C548
; WHAT IT DOES: Walks by ListSpeedProbe117D (with OBJ_WORK_F as last set), then sets OBJ_WORK_F to its facing for
; the next frame; while waiting on its pattern (WaitThenStepPattern117D C clear), goes to state 3 once the player
; is less than $4E away along X (Stage 0B's overlay).
; HOW: A call, a store, a call, DistanceXToPlayer and a compare.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WalkForwardUntilNear117D:
.a8
.i8
    CALL ListSpeedProbe117D
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_F,x
    jsr WaitThenStepPattern117D
    bcs @at0
    CALL VecDistanceXToPlayer
    cmp #$4E
    bcs @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original WaitThenStepPattern117D 71:C598
; WHAT IT DOES: Counts OBJ_WORK_D down, returning with C clear; once it is 0, takes the next wait from the table by
; OBJ_WORK_I, restarts the animation in state 4, substate 0 and returns with C set (Stage 0B's overlay).
; HOW: DEC, or OBJ_WORK_I's low three bits indexing the waits.
; Entry: X the object. Exit: C set (true) when the wait had run out and the object went to state 4; its callers read
; C only.
; @disc bytes WaitThenStepPattern117DWaits 71:C5BE 8
WaitThenStepPattern117D:
.a8
.i8
    lda OBJ_WORK_D,x
    beq @at0
    dec OBJ_WORK_D,x
    clc
    rts
@at0:
    lda OBJ_WORK_I,x
    and #$07
    tay
    lda WaitThenStepPattern117DWaits,y
    sta OBJ_WORK_D,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    sec
    rts

; @original WalkBackUntilFar117D 71:C5C6
; WHAT IT DOES: Walks by ListSpeedProbe117D (with OBJ_WORK_F as last set), then sets OBJ_WORK_F to its facing
; flipped for the next frame; while waiting on its pattern (WaitThenStepPattern117D C clear), goes to state 2 once
; the player is $60 or more away along X (Stage 0B's overlay).
; HOW: A call, an EOR and a store, a call, DistanceXToPlayer and a compare.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WalkBackUntilFar117D:
.a8
.i8
    CALL ListSpeedProbe117D
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_F,x
    jsr WaitThenStepPattern117D
    bcs @at0
    CALL VecDistanceXToPlayer
    cmp #$60
    bcc @at0
    lda #$02
    sta OBJ_STATE,x
@at0:
    rts

; @original PlayC684AndStartKind32_117D 71:C668
; WHAT IT DOES: Plays the frame list at $C684; when it ends goes to state 3 (ToState3_117D), and when the frame
; changes runs StartKind32AtStep5_117D (Stage 0B's overlay).
; HOW: StepObjectFrames, then a jump or the piece. The list pointer is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PlayC684AndStartKind32_117D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_C684)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq ToState3_117D
    bcc @at0
    jmp StartKind32AtStep5_117D
@at0:
    rts

; @original ToState3_117D 71:C67B
; WHAT IT DOES: Puts the object in state 3, substate 0 (Stage 0B's overlay).
; HOW: Two stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ToState3_117D:
.a8
.i8
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original StartKind32AtStep5_117D 71:C691
; WHAT IT DOES: At step 5 of the object's frame list, plays sound 6 and starts an object of kind $32 at its place
; in a free slot from $30, with its facing and the substate less 1 in OBJ_WORK_E (Stage 0B's overlay).
; HOW: A compare, SoundCommand, FindFreeSlotFrom30, StartObjectAtPlace, stores.
; Entry: X the object; Y as the caller left it (the sound command saves it). Exit: X kept; no caller reads more (it
; ends an object's handler).
StartKind32AtStep5_117D:
.a8
.i8
    lda OBJ_ANIM_STEP,x
    cmp #$05
    bne @at0
    lda #$06
    CALL VecSoundCommand
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$32
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda OBJ_SUBSTATE,x
    dec a
    sta OBJ_WORK_E,y
@at0:
    rts

; @original PlayC6C8AndStartKind32_117D 71:C6B5
; WHAT IT DOES: Plays the frame list at $C6C8; when it ends goes to state 3 (ToState3_117D), and when the frame
; changes runs StartKind32AtStep5_117D (Stage 0B's overlay).
; HOW: StepObjectFrames, then a jump or the piece. The list pointer is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PlayC6C8AndStartKind32_117D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_C6C8)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq ToState3_117D
    bcc @at0
    jmp StartKind32AtStep5_117D
@at0:
    rts

; @original PlayC6E6AndStartKind32_117D 71:C6D3
; WHAT IT DOES: Plays the frame list at $C6E6; when it ends goes to state 3 (ToState3_117D), and when the frame
; changes runs StartKind32AtStep5_117D (Stage 0B's overlay).
; HOW: StepObjectFrames, then a jump or the piece. The list pointer is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PlayC6E6AndStartKind32_117D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_C6E6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq ToState3_117D
    bcc @at0
    jmp StartKind32AtStep5_117D
@at0:
    rts

; @original PlayC725MovingAlongX117D 71:C6F5
; WHAT IT DOES: Plays the frame list at $C725; when it ends goes to state 3 (ToState3_117D); otherwise sets the X
; speed its facing gives and, from step 2 of the list, moves along X with probe height 6, turning round at walls
; (BounceAtWalls) (Stage 0B's overlay).
; HOW: StepObjectFrames, a table read by twice OBJ_FACING_LEFT, a compare of OBJ_ANIM_STEP, BounceAtWalls. OBJ_VX is one 16-bit copy from the table (X holds the doubled slot, restored); the list pointer is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes PlayC725MovingAlongX117DSpeeds 71:C73E 4
PlayC725MovingAlongX117D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_C725)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    jmp ToState3_117D
@at0:
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda PlayC725MovingAlongX117DSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda OBJ_ANIM_STEP,x
    cmp #$02
    bcc @at1
    lda #$06
    sta <SpriteFlipMask
    CALL BounceAtWalls
@at1:
    rts

; @original LeapByNextFacing117E 71:C989
; WHAT IT DOES: Gives the object a Y speed high byte of -2 and an X speed high byte by the facing of the next slot,
; and steps the state on (Stage 0B's overlay).
; HOW: A store, a table read by the next slot's OBJ_FACING_LEFT, INC. The high bytes of OBJ_VY and OBJ_VX alone are stored (byte data).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes LeapByNextFacing117ESpeeds 71:C99B 2
LeapByNextFacing117E:
.a8
.i8
    ldy OBJ_FACING_LEFT+1,x
    lda LeapByNextFacing117ESpeeds,y
    xba
    txa
    asl a
    tay
    lda #$FE
    sta OBJ_VY+1,y
    xba
    sta OBJ_VX+1,y
    inc OBJ_STATE,x
    rts

; @original FallUnlimited117E 71:C99D
; WHAT IT DOES: Adds gravity to the object's Y speed with no limit and moves it by its speed (Stage 0B's overlay).
; HOW: ApplyGravityUnlimited and ApplyVelocity.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallUnlimited117E:
.a8
.i8
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original CountFaceBreakAndAct117E 71:C9A3
; WHAT IT DOES: Counts OBJ_WORK_D up, faces the player in some states (FacePlayerInStates117E_1AF), breaks once
; dead (BreakWhenDead117E), then runs its state's routine (JumpByState117E) (Stage 0B's overlay).
; HOW: INC, two calls, a jump.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountFaceBreakAndAct117E:
.a8
.i8
    inc OBJ_WORK_D,x
    CALL FacePlayerInStates117E_1AF
    jsr BreakWhenDead117E
    jmp JumpByState117E

; @original BreakWhenDead117E 71:C9D0
; WHAT IT DOES: An object in a state below $0B with OBJ_HIT_STATUS bit 7 set clears the slot after it, stops being
; hit-tested, restarts its animation, sets OBJ_WORK_L to $40 and goes to state $0B (Stage 0B's overlay).
; HOW: A compare of the state, a test of bit 7, ClearObject on the next slot, stores.
; Entry: X the object. Exit: X kept; its caller reads nothing more.
BreakWhenDead117E:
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

; @original JumpByState117E 71:C9F7
; WHAT IT DOES: Runs the routine the table gives for the object's state (Stage 0B's overlay).
; HOW: A jump table by the state through zTemp00-01. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X the object. Exit: as the routine it goes to.
; @disc code JumpByState117EJumps 71:CA09 12 pick=CA21:LoadAndStart30_117E,CA4B:StopOnLandingThen117E_24B,CA5C:PatrolList0_117E,CB1F:PatrolList3_117E,CB40:GuardThenRush117E,CB6D:ListCheckThenRush117E,CBE6:ListStrikeThenState4_117E,CC25:TurnToAttack117E,CC5E:ListByWorkIStomp117E,CCD9:ListKeepingPace117E,CD21:StrikeByFrame117E,CD95:ShedKind9CThenClear117E
JumpByState117E:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda JumpByState117EJumps,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original SlowToPlayer117E 71:CACF
; WHAT IT DOES: When the player is less than 5 pixels away along X, sets the X speed to that many pixels and
; OBJ_WORK_H to SideOfPlayer's bit 0 flipped (Stage 0B's overlay).
; HOW: DistanceXToPlayer and a compare, stores, SideOfPlayer and an EOR. OBJ_VX = distance * 256 is one 16-bit store (the distance parked in B with xba); Y kept (SLOT2/YKEEP).
; Entry: X the object. Exit: Y kept; no flag or A its caller (ListByAThenCheck117E) reads.
SlowToPlayer117E:
.a8
.i8
    CALL VecDistanceXToPlayer
    cmp #$05
    bcs @at0
    xba
    SLOT2
    lda #$00
    rep #$20
    .a16
    sta OBJ_VX,y
    sep #$20
    .a8
    YKEEP
    CALL VecSideOfPlayer
    and #$01
    eor #$01
    sta OBJ_WORK_H,x
@at0:
    rts

; @original State4Or7ByPlayerNear117E 71:CAEF
; WHAT IT DOES: When the player is less than $20 away along Y, restarts the animation with OBJ_WORK_K 1 in state 4;
; else when less than $18 away along X, restarts it with OBJ_WORK_K 2 in state 7 (Stage 0B's overlay).
; HOW: DistanceYToPlayer, DistanceXToPlayer, compares and stores.
; Entry: X the object. Exit: nothing its callers (PatrolList0_117E, PatrolList3_117E) read.
State4Or7ByPlayerNear117E:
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

; @original State8WhenWorkFEnds117E 71:CC46
; WHAT IT DOES: Counts OBJ_WORK_F down; at 0 restarts the animation, sets OBJ_WORK_I to SideOfPlayer's bit 1 (above
; the player) and goes to state 8 (Stage 0B's overlay).
; HOW: DEC, stores, SideOfPlayer and an LSR.
; Entry: X the object. Exit: nothing its caller (TurnToAttack117E) reads.
State8WhenWorkFEnds117E:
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

; @original ShedKind9CThenClear117E 71:CD95
; WHAT IT DOES: Sets sprite attribute $8F, plays the frame list at $CDBC and counts OBJ_WORK_L down, clearing the
; object at 0; when the count matches one of eight values runs StartKind9CByIndex117E (Stage 0B's overlay).
; HOW: A store, StepObjectFrames, DEC, ClearObject, a search of the counts by Y. The list pointer is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes ShedKind9CThenClear117ECounts 71:CDF6 8
ShedKind9CThenClear117E:
.a8
.i8
    lda #$8F
    sta OBJ_SPRITE_ATTR,x
    rep #$20
    .a16
    lda #.loword(AnimList_71_CDBC)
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
    cmp ShedKind9CThenClear117ECounts,y
    beq StartKind9CByIndex117E
    iny
    cpy #$08
    bcc @at1
    rts

; @original StartKind9CByIndex117E 71:CDCB
; WHAT IT DOES: Starts an object of kind $9C at the object's place in a free slot from $30, plays sound $15, gives
; the new object the X and Y speed high bytes of the pair for index Y and moves it once by its speed (Stage 0B's
; overlay).
; HOW: FindFreeSlotFrom30, StartObjectAtPlace, SoundCommand, a table read by twice the index, ApplyVelocity with X
; and Y swapped; X kept in zClimbStepBefore, the index in zBurstCount. The new object's speed high bytes alone are stored (byte data), its slot doubled in X and Y kept.
; Entry: X the object, Y which of the eight pieces. Exit: X the object, read back from zRichterObject when a slot was
; found.
; @disc bytes StartKind9CByIndex117ESpeeds 71:CDFE 16
StartKind9CByIndex117E:
.a8
.i8
    stx <zClimbStepBefore
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$9C
    CALL VecStartObjectAtPlace
    lda #$15
    CALL VecSoundCommand
    lda <zBurstCount
    asl a
    tax
    lda StartKind9CByIndex117ESpeeds+1,x
    xba
    lda StartKind9CByIndex117ESpeeds,x
    phy
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    xba
    sta OBJ_VY+1,x
    ply
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zClimbStepBefore
@at0:
    rts

; @disc bytes AnimList_CFF2 71:CFF2 5
; @original CrossScreenOnWave117E 71:CF24
; WHAT IT DOES: In state 0 starts the object from its record at Y $C0 (OBJ_START_ARG not 0) or the player's Y plus
; $0C, and by the player's X and facing either at X $FFF0 facing left with X speed $0110 or at X $0110 with X speed
; $FEF0; when PlayerDistanceSum's low two bits are 0 also sets OBJ_WORK_C $21, OBJ_WORK_F 1 and sprite attribute
; $8C. After that plays the frame list at $CFF2 (2 added to a new frame while moving up), moves along X and along Y
; by $0240 scaled by the cosine of OBJ_WORK_D, and adds $0280 to OBJ_WORK_D-E (Stage 0B's overlay).
; HOW: LoadObjectRecord, reads of slot 0's Y, X and facing with compares of X against $78 and $88,
; PlayerDistanceSum; then StepObjectFrames, ApplyVelocityX, ScaleByCosine, ApplyVelocityY and a 16-bit add. OBJ_Y, OBJ_X, OBJ_VX, OBJ_VY are 16-bit stores/adds/copies (the slot doubled once in Y); OBJ_VY's sign is tested as the word; the list pointer and the speed word $0240 are 16-bit stores; OBJ_WORK_D-E are separate byte arrays, added as bytes.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CrossScreenOnWave117E:
.a8
.i8
    lda OBJ_STATE,x
    beq @lb1
    jmp @at0
@lb1:
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda OBJ_START_ARG,x
    beq @at1
    rep #$20
    .a16
    lda #$00C0
    sta OBJ_Y,y
    sep #$20
    .a8
    bra @at2
@at1:
    rep #$20
    .a16
    clc
    lda OBJ_Y
    adc #$000C
    sta OBJ_Y,y
    sep #$20
    .a8
@at2:
    lda OBJ_X
    cmp #$78
    bcc @at3
    cmp #$88
    bcs @at4
    lda OBJ_FACING_LEFT
    beq @at3
@at4:
    lda #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
    .a16
    lda #$FFF0
    sta OBJ_X,y
    lda #$0110
    sta OBJ_VX,y
    sep #$20
    .a8
    bra @at5
@at3:
    rep #$20
    .a16
    lda #$0110
    sta OBJ_X,y
    lda #$FEF0
    sta OBJ_VX,y
    sep #$20
    .a8
@at5:
    CALL VecPlayerDistanceSum
    and #$03
    bne @at6
    lda #$21
    sta OBJ_WORK_C,x
    lda #$01
    sta OBJ_WORK_F,x
    lda #$8C
    sta OBJ_SPRITE_ATTR,x
@at6:
    rts
@at0:
    lda #>AnimList_CFF2
    sta <zTemp11
    lda #<AnimList_CFF2
    sta <zTemp10
    CALL VecStepObjectFrames
    bcc @at7
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sep #$20
    .a8
    bpl @at7
    lda OBJ_FRAME,x
    clc
    adc #$02
    sta OBJ_FRAME,x
@at7:
    CALL VecApplyVelocityX
    rep #$20
    .a16
    lda #$0240
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_D,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <SpriteFlipMask
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    lda OBJ_WORK_F,x
    asl a
    tay
    lda OBJ_WORK_E,x
    clc
    adc #$80
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    adc #$02
    sta OBJ_WORK_D,x
    rts

; @original StartFromRecord117F 71:D152
; WHAT IT DOES: Starts the object from its record (Stage 0B's overlay).
; HOW: LoadObjectRecord.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartFromRecord117F:
.a8
.i8
    CALL VecLoadObjectRecord
    rts

; @original ActByStateThenHoldPrevious117F 71:D266
; WHAT IT DOES: Counts OBJ_WORK_I up, faces the player in some states (FacePlayerInStates117F_296), goes to state 5
; once dead (State5WhenDead117F), takes its frame's hit box (HitBoxByFrameRow117F), runs its state's routine
; (JumpByStateTable117F278) and then HoldPreviousWhileHealth17_117F (Stage 0B's overlay).
; HOW: INC, four calls, a jump.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ActByStateThenHoldPrevious117F:
.a8
.i8
    inc OBJ_WORK_I,x
    CALL FacePlayerInStates117F_296
    jsr State5WhenDead117F
    CALL HitBoxByFrameRow117F
    CALL JumpByStateTable117F278
    jmp HoldPreviousWhileHealth17_117F

; @original State5WhenDead117F 71:D2B7
; WHAT IT DOES: An object in a state below 5 with OBJ_HIT_STATUS bit 7 set restarts its animation in state 5,
; substate 0 (Stage 0B's overlay).
; HOW: A compare of the state, a test of bit 7, stores.
; Entry: X the object. Exit: X kept; its caller reads nothing more.
State5WhenDead117F:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$05
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original HoldPreviousWhileHealth17_117F 71:D328
; WHAT IT DOES: With OBJ_WORK_J 0: while its health is $17 or more, puts the slot before it at its place with its
; facing and sprite attribute and moves that slot once by the X and Y speed high bytes the table gives by its frame
; less 2 (X turned round when facing left); once its health is below $17, steps that slot's state on, sets
; OBJ_WORK_J to 1 and clears bits 0 and 1 of its OBJ_PACE (Stage 0B's overlay).
; HOW: A compare of OBJ_HEALTH, INC, an AND, CopyObjectPlace, a table read by twice the frame less 2,
; NegateVelocityX and ApplyVelocity with X and Y swapped. The previous slot's speed high bytes alone are stored (byte data), its slot doubled in X and Y kept.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes HoldPreviousWhileHealth17_117FOffsets 71:D810 32
HoldPreviousWhileHealth17_117F:
.a8
.i8
    lda OBJ_WORK_J,x
    bne @at0
    lda OBJ_HEALTH,x
    cmp #$17
    bcs @at1
    inc OBJ_STATE-1,x
    inc OBJ_WORK_J,x
    lda OBJ_PACE,x
    and #$FC
    sta OBJ_PACE,x
    rts
@at1:
    txa
    tay
    dey
    CALL VecCopyObjectPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda OBJ_SPRITE_ATTR,x
    sta OBJ_SPRITE_ATTR,y
    phx
    lda OBJ_FRAME,x
    sec
    sbc #$02
    asl a
    tax
    lda HoldPreviousWhileHealth17_117FOffsets+1,x
    xba
    lda HoldPreviousWhileHealth17_117FOffsets,x
    phy
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    xba
    sta OBJ_VY+1,x
    ply
    plx
    SXY_KEEP
    lda OBJ_FACING_LEFT,x
    beq @at2
    CALL VecNegateVelocityX
@at2:
    CALL VecApplyVelocity
    SXY_KEEP
@at0:
    rts

; @original LockScrollAtScreen3_117F 71:D3BE
; WHAT IT DOES: Once ScrollXHiScreen is 3, sets the scroll's start along X (ScrollXMinHi) to 3, OBJ_WORK_D to $60
; and HitAttackFlags to 2, and steps the substate on (Stage 0B's overlay).
; HOW: A compare, stores, INC.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LockScrollAtScreen3_117F:
.a8
.i8
    lda ScrollXHiScreen
    cmp #$03
    bne @at0
    lda #$03
    sta ScrollXMinHi
    lda #$60
    sta OBJ_WORK_D,x
    lda #$02
    sta HitAttackFlags
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original PlayD6D2ShedKind9E117F 71:D6AB
; WHAT IT DOES: Sets sprite attribute $10 and plays the frame list at $D6D2; while it runs counts OBJ_WORK_D down
; and starts its $9E objects on their counts (StartKind9EOnCount117F); when it ends clears the object with
; OBJ_START_ARG not 0, or else sets frame 0 and steps the substate on (Stage 0B's overlay).
; HOW: A store, StepObjectFrames, DEC and a jump, or ClearObject, or stores. The list pointer is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PlayD6D2ShedKind9E117F:
.a8
.i8
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    rep #$20
    .a16
    lda #.loword(AnimList_71_D6D2)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    dec OBJ_WORK_D,x
    jmp StartKind9EOnCount117F
@at0:
    lda OBJ_START_ARG,x
    beq @at1
    JUMP VecClearObject
@at1:
    stz OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
    rts

; @original StartKind9EOnCount117F 71:D6DD
; WHAT IT DOES: When OBJ_WORK_D matches one of eight counts, starts an object of kind $9E at the object's place in
; a free slot from $30, plays sound $18, gives the new object the X and Y speed high bytes of that count's pair and
; moves it once by its speed (Stage 0B's overlay).
; HOW: A search of the counts by Y, FindFreeSlotFrom30, StartObjectAtPlace, SoundCommand, a table read by twice the
; index, ApplyVelocity with X and Y swapped; X kept in zClimbStepBefore, the index in zBurstCount. The new object's speed high bytes alone are stored (byte data), its slot doubled in X and Y kept.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes StartKind9EOnCount117FCounts 71:D717 8
; @disc bytes StartKind9EOnCount117FSpeeds 71:D71F 16
StartKind9EOnCount117F:
.a8
.i8
    CLY_KEEP
@at1:
    lda OBJ_WORK_D,x
    cmp StartKind9EOnCount117FCounts,y
    beq @at0
    iny
    cpy #$08
    bcc @at1
    rts
@at0:
    stx <zClimbStepBefore
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$9E
    CALL VecStartObjectAtPlace
    lda #$18
    CALL VecSoundCommand
    lda <zBurstCount
    asl a
    tax
    lda StartKind9EOnCount117FSpeeds+1,x
    xba
    lda StartKind9EOnCount117FSpeeds,x
    phy
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    xba
    sta OBJ_VY+1,x
    ply
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zClimbStepBefore
@at2:
    rts

; @original StartOffsetByFacing117F 71:D764
; WHAT IT DOES: In state 0 starts the object from its record, sets its X speed's high byte by its facing and its Y
; speed's high byte to $1B, and moves it once by its speed; in any other state runs PlayD7B2HitBoxByFrame117F
; (Stage 0B's overlay).
; HOW: LoadObjectRecord, a table read by OBJ_FACING_LEFT, a store, ApplyVelocity. OBJ_VX's and OBJ_VY's high bytes alone are stored (byte data).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes StartOffsetByFacing117FSpeeds 71:D77E 2
StartOffsetByFacing117F:
.a8
.i8
    lda OBJ_STATE,x
    bne PlayD7B2HitBoxByFrame117F
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    lda StartOffsetByFacing117FSpeeds,y
    xba
    txa
    asl a
    tay
    lda #$1B
    sta OBJ_VY+1,y
    xba
    sta OBJ_VX+1,y
    ldy OBJ_FACING_LEFT,x
    CALL VecApplyVelocity
    rts

; @original PlayD7B2HitBoxByFrame117F 71:D780
; WHAT IT DOES: Plays the frame list at $D7B2, clearing the object when it ends; otherwise gives it the hit box
; offsets and half sizes of the record its frame less $2C picks (Stage 0B's overlay).
; HOW: StepObjectFrames, ClearObject, four table reads by four times the frame less $2C. The list pointer is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes PlayD7B2HitBoxByFrame117FBoxes 71:D966 32
PlayD7B2HitBoxByFrame117F:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_D7B2)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    lda OBJ_FRAME,x
    sec
    sbc #$2C
    asl a
    asl a
    tay
    lda PlayD7B2HitBoxByFrame117FBoxes,y
    sta OBJ_HITBOX_DX,x
    lda PlayD7B2HitBoxByFrame117FBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda PlayD7B2HitBoxByFrame117FBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda PlayD7B2HitBoxByFrame117FBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original LeapByFacing117F 71:D7DF
; WHAT IT DOES: In substate 0 sets the X speed its facing gives and the Y speed's high byte to -2, clears bit 1 of
; OBJ_LOOP_FLAGS (so it can be cleared far off screen) and steps the substate on; in any other substate runs
; FallUnderGravity1180 (Stage 0B's overlay).
; HOW: A table read by twice OBJ_FACING_LEFT, stores, an AND, INC. OBJ_VX is one 16-bit copy from the table; OBJ_VY's high byte alone is stored (byte data).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc bytes LeapByFacing117FSpeeds 71:D806 4
LeapByFacing117F:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne FallUnderGravity1180
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LeapByFacing117FSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    lda #$FE
    sta OBJ_VY+1,x
    plx
    lda OBJ_LOOP_FLAGS,x
    and #$FD
    sta OBJ_LOOP_FLAGS,x
    inc OBJ_SUBSTATE,x
    rts

; @original FallUnderGravity1180 71:D80A
; WHAT IT DOES: Adds gravity to the object's Y speed and moves it by its speed (Stage 0B's overlay).
; HOW: ApplyGravity and ApplyVelocity.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallUnderGravity1180:
.a8
.i8
    CALL VecApplyGravity
    JUMP VecApplyVelocity

; @original FrameByStartArg1180 71:D98E
; WHAT IT DOES: In state 0 starts the object from its record with frame OBJ_START_ARG and sprite set 6 (Stage 0B's
; overlay).
; HOW: LoadObjectRecord and stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FrameByStartArg1180:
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

; AnimList_70_BC47: an animation list the routines point at
; @disc bytes AnimList_70_BC47 70:BC47 9
; AnimList_71_C684: an animation list the routines point at
; @disc bytes AnimList_71_C684 71:C684 13
; AnimList_71_C6C8: an animation list the routines point at
; @disc bytes AnimList_71_C6C8 71:C6C8 11
; AnimList_71_C6E6: an animation list the routines point at
; @disc bytes AnimList_71_C6E6 71:C6E6 15
; AnimList_71_C725: an animation list the routines point at
; @disc bytes AnimList_71_C725 71:C725 25
; AnimList_71_CDBC: an animation list the routines point at
; @disc bytes AnimList_71_CDBC 71:CDBC 15
; AnimList_71_D6D2: an animation list the routines point at
; @disc bytes AnimList_71_D6D2 71:D6D2 11
; AnimList_71_D7B2: an animation list the routines point at
; @disc bytes AnimList_71_D7B2 71:D7B2 21
