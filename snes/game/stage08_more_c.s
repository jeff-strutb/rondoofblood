; asm/rondo/object/stage08_more_c.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md; house style:
; snes/game/object_loop.s and player_input.s. The words of a slot (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached with the
; slot doubled in an index register around the instructions that touch them (macros below, slot.inc, batch1.inc).
; The tables the routines read are the disc's own bytes (the @disc lines); pointers in them, and the animation
; lists the routines hand to StepObjectFrames (zTemp10-11), are the SNES's own addresses of copies in this file.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export ActByState0D2D_284, CountDownOnHitResult0D2D, ActByArg0D2D, ActBySubstate0D2D
.export HitRoutineByArg0D2D, ReturnCarryClear0D2D, CheckPlayerStillNoPad0D2D, ActByState0D2D_3CF
.export MoveAndSwingByCosine0D2D, ActByState0D2D_4D6, FollowLinkOrLeaveScreen0D2D, RunKindsInBankC0D5A
.export RunStateTableInBank19_0D5A, RunOtherStateTableInBank19_0D5A, BecomeKind9CLowOrByState0D5B, FacePlayerThenActByDistance0D5B
.export ActAndKeepAngleHistory0D5B, FlashChainWhileInvuln0D5B, ActByState0D5B_356, SwingChainThenPickRandom0D5B
.export AngleToPlayerFromNinthSlot0D5B, MoveChainThenBySubstate0D5B, AimChainIfPlayerBelow0D5B, ChainToState2_0D5B
.export TurnAngleToZeroBy2_0D5B, AimChainAfterWait0D5B, AimChainAtPlayer0D5B, ClampAngle50ToB0_0D5B
.export TurnToZeroThenState1_0D5B, DropChainThenFall0D5B, ChainToState3_0D5B, ActByState0D5B_715
.export TurnToAimThenState1_0D5B, ActBySubstate0D5C_019, FallToFloorOrClear0D5C, StartWithCounts8And9_0D5C
.export ActBySubstate0D5C_275, ActByState0D5C_3ED, StartFromRecord0D5C, StartFromRecordInState0_0D5C
.export ActByState0D5C_542, ActAndThrowPartBelow0D5D, StartDeathFall0D5D, ActByState0D5D_45C
.export LandThenNextState0D5D, WalkForwardUntilNear0D5D, WalkBackUntilFar0D5D, ActBySubstate0D5D
.export PlayListC60FAndShoot0D5D, ShootKind37AtStep5_0D5D, PlayListC653AndShoot0D5D, PlayListC671AndShoot0D5D
.export BounceAndShootThenClear0D5D, ActByState0D5D_776, StartWithSpeedByWorkE0D5D, ActByState0D5E_0A6
.export FallUnderGravity0D5E, WalkTowardUntilNear0D5E, TurnAtLedgeOrWall0D5E, WalkAwayUntilFar0D5E
.export ActBySubstate0D5E, ActByStateAfterStruckCheck0D5E, WalkForwardUntilClose0D5E, WalkBackUntilAway0D5E
.export RoamAndKeepSpeedHistory0D5E, ActByState0D5F_083, BlockActUnlessSlowed0D5F, BlockContact14By20_0D5F
.export State4WhenDead0D5F, SkipFrameWhenSlowed0D5F, StartWithKind52Followers0D5F, CountBothWaits0D5F
.export CountWaitThenState2_0D5F, CountWaitThenState3_0D5F, ActBySubstate0D5F, ActByState0D5F_54A
.export ActThenKeepYOfSlot0D5F, ActByState0D5F_630, WaitThenSoundAndHitBox0D5F, StartWithFrameFromArg0D5F
.export ActByState0D60, ProbeFloorThreePoints0D60, FloorUnderCentre0D60, MoveXAndBounceOffWalls0D60
.export RideSlotAndCarryPlayer0D60, RollAndLandOnFloor0D60, RollUntilFloorEnds0D60, CarryThenState2_0D60
.export CarryAndCountToState3_0D60, RollFrames0D60, ActByKind59To5C0D6C, DrawList6AndSetScroll0D6C
.export CountDownAndDrawLists0D6C, CountUpThenRestoreScroll0D6C, DrawBlockListToVram0D6C, ReturnForKind5A0D6C
.export ActByStateKind5B0D6C, StartKind5CRowsThenMask0D6C, SpawnKind9EEvery8Counts0D6C, FlyAndFallKind5C0D6C

.export NoRoutine08_C39D, NoRoutine08_C8C0
.segment "CODE"
.a8
.i8

; --- helpers of this file -------------------------------------------------------------------------------------------
; Words of a slot (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached with the slot doubled in an index register, around a run
; of instructions that touch them. The register that is doubled is saved on the stack and put back after the run, with
; the accumulator and every flag the original's next instruction may read kept (YKEEP, XKEEP: slot.inc; SLOT_Y2:
; batch1.inc). Where the run starts with a load into A and no carry is read before it is set, the lighter forms are
; used (A, N, Z and C are lost across the prologue, N and Z across the epilogue).

; YDBL: Y := 2 * Y (the slot already in Y), the old Y on the stack; A and every flag kept.
.macro YDBL
    phy
    php
    pha
    tya
    asl a
    tay
    pla
    plp
.endmacro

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

; @disc load stage 8

; @original ActByState0D2D_284 81:C284
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByState0D2D_284Jumps 81:C296 3 pick=C29C:SetUpByStartArg0D2D,C2F4:CountDownOnHitResult0D2D,C30D:ActByArg0D2D
ActByState0D2D_284:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByState0D2D_284Jumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original CountDownOnHitResult0D2D 81:C2F4
; WHAT IT DOES: Runs HitRoutineByArg0D2D; when that returns C set, counts OBJ_WORK_E down and steps the state on at
; zero, and otherwise reloads OBJ_WORK_E from OBJ_WORK_D (Stage 08's overlay).
; HOW: A call, then DEC or INC, or a copy.
; Entry: X the object. Exit: X kept; no caller reads more.
CountDownOnHitResult0D2D:
    .a8
    .i8
    jsr HitRoutineByArg0D2D
    bcc @at0
    lda OBJ_WORK_E,x
    beq @at1
    dec OBJ_WORK_E,x
    rts
@at1:
    inc OBJ_STATE,x
    rts
@at0:
    lda OBJ_WORK_D,x
    sta OBJ_WORK_E,x
    rts

; @original ActByArg0D2D 81:C30D
; WHAT IT DOES: Runs the routine for the object's OBJ_START_ARG (Stage 08's overlay).
; HOW: A jump table by OBJ_START_ARG. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByArg0D2DJumps 81:C234 20 pick=C31F:ActBySubstate0D2D
ActByArg0D2D:
    .a8
    .i8
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByArg0D2DJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original ActBySubstate0D2D 81:C31F
; WHAT IT DOES: Runs the routine for the object's substate (Stage 08's overlay).
; HOW: A jump table by the substate. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActBySubstate0D2DJumps 81:C331 2 pick=C335:FrameAndTimerByArgSound0D2D,C34D:RiseThenBecomeKind0D2D
ActBySubstate0D2D:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActBySubstate0D2DJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original HitRoutineByArg0D2D 81:C37D
; WHAT IT DOES: Clears the object's invulnerability timer; when it has taken a hit of 1 to 4 (not a damaging one)
; this frame, runs the routine a table gives by OBJ_START_ARG, else returns C clear (Stage 08's overlay).
; HOW: A store, a compare of OBJ_HIT_TAKEN, then a jump table by OBJ_START_ARG or CLC. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: C clear when no such hit was taken; else as the routine for OBJ_START_ARG leaves it
; (returned: CountDownOnHitResult0D2D branches on it); X kept.
; @disc code HitRoutineByArg0D2DJumps 81:C25C 20 pick=C3C0:CheckPlayerStillNoPad0D2D,C39D:NoRoutine08_C39D
HitRoutineByArg0D2D:
    .a8
    .i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
    .a16
    lda HitRoutineByArg0D2DJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)
@at0:
    clc
    rts

; @original ReturnCarryClear0D2D 81:C3BE
; WHAT IT DOES: Returns with C clear; the piece CheckPlayerStillNoPad0D2D ends in (Stage 08's overlay).
; HOW: CLC.
; Entry: nothing in the registers. Exit: C clear (returned false).
ReturnCarryClear0D2D:
    .a8
    .i8
    clc
    rts

; @original CheckPlayerStillNoPad0D2D 81:C3C0
; WHAT IT DOES: Says whether the player (slot 0) is in state 0 with no button or direction held (Stage 08's
; overlay).
; HOW: A compare of slot 0's state and a test of zPadHeld.
; Entry: nothing in the registers. Exit: C set when the player is in state 0 and zPadHeld is 0, else C clear
; (returned).
CheckPlayerStillNoPad0D2D:
    .a8
    .i8
    lda OBJ_STATE
    cmp #$00
    bne @at0
    lda <zPadHeld
    bne ReturnCarryClear0D2D
    sec
    rts
@at0:
    clc
    rts

; @original ActByState0D2D_3CF 81:C3CF
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByState0D2D_3CFJumps 81:C3E1 3 pick=C3E7:StartSevenLinks0D2D,C448:FollowLinkAtAngle0D2D,C477:SwingLinkByCosine0D2D
ActByState0D2D_3CF:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByState0D2D_3CFJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original MoveAndSwingByCosine0D2D 81:C493
; WHAT IT DOES: Moves the object by its speed and swings the 16-bit angle OBJ_WORK_D-E by a cosine of OBJ_WORK_F,
; which steps by 2; when that wraps to 0 the angle goes back to $40; the tail of SwingLinkByCosine0D2D (Stage 08's
; overlay).
; HOW: ApplyVelocity, ScaleByCosine of a word from a table by OBJ_START_ARG, a 16-bit add, an add of 2.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes MoveAndSwingByCosine0D2DSwings 81:C4D0 24
MoveAndSwingByCosine0D2D:
    .a8
    .i8
    CALL VecApplyVelocity
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
    .a16
    lda MoveAndSwingByCosine0D2DSwings,y
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_F,x
    CALL VecScaleByCosine
    lda OBJ_WORK_E,x
    clc
    adc <SpriteFlipMask
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    adc <zPlaneRowsLeft
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    clc
    adc #$02
    sta OBJ_WORK_F,x
    bne @at0
    lda #$40
    sta OBJ_WORK_D,x
    stz OBJ_WORK_E,x
@at0:
    rts

; @original ActByState0D2D_4D6 81:C4D6
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByState0D2D_4D6Jumps 81:C4E8 3 pick=C4EE:StartLinkByIndex0D2D,C448:FollowLinkAtAngle0D2D,C51B:FollowLinkOrLeaveScreen0D2D
ActByState0D2D_4D6:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByState0D2D_4D6Jumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original FollowLinkOrLeaveScreen0D2D 81:C51B
; WHAT IT DOES: With OBJ_WORK_G 0, clears the object once its X is $160 or more or below -$60; else clears it
; unless the slot below holds kind $C4, and otherwise puts it at that slot's place, sets a speed of $0800 at angle
; OBJ_WORK_D, and moves and swings it (MoveAndSwingByCosine0D2D) (Stage 08's overlay).
; HOW: Compares of the X bytes and ClearObject; a kind compare, CopyObjectPlaceBack, SetVelocityFromAngle, then the
; piece.
; Entry: X the object. Exit: X kept; no caller reads more.
FollowLinkOrLeaveScreen0D2D:
    .a8
    .i8
    lda OBJ_WORK_G,x
    bne @at0
    phx
    txa
    asl a
    tax
    lda OBJ_X,x                 ; the position's halves, tested one at a time (byte data)
    sta <zTemp00
    lda OBJ_X+1,x
    plx
    ora #$00                    ; N and Z from the high byte again (PLX took them)
    beq @at1
    bmi @at2
    lda <zTemp00
    cmp #$60
    bcc @at3
    JUMP VecClearObject
@at3:
    rts
@at2:
    lda <zTemp00
    cmp #$A0
    bcs @at4
    JUMP VecClearObject
@at4:
    rts
@at0:
    lda OBJ_KIND-1,x
    cmp #$C4
    beq @at5
    JUMP VecClearObject
@at5:
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    stz <zTemp00
    lda #$08
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    jmp MoveAndSwingByCosine0D2D
@at1:
    rts

; @original RunKindsInBankC0D5A 70:AC4D
; WHAT IT DOES: Maps bank $0C past zRamBaseBank at $C000, runs ActByKind59To5C0D6C there, then maps bank 9 back
; (Stage 08's overlay).
; HOW: TAM of MPR6, a call, then the piece.
; Entry: X the object. Exit: X kept; no caller reads more.
RunKindsInBankC0D5A:
    .a8
    .i8
    CALL RunKindsInBankC0D5AMapBank
    jsr ActByKind59To5C0D6C
    JUMP MapBank9AtC000_0D5A

; @original MapBank9AtC000_0D5A 70:AC57
; WHAT IT DOES: Maps bank 9 past zRamBaseBank at $C000 (Stage 08's overlay).
; HOW: An add and TAM of MPR6.
; Entry: D as the caller left it. Exit: MPR6 the bank nine above zRamBaseBank; no caller reads a register.
; (not converted: puts bank 9 (above zRamBaseBank) back at $C000, the game cod...; see hw/stage08_more_c.txt)

; @original RunStateTableInBank19_0D5A 70:AC60
; WHAT IT DOES: Maps bank $19 past zRamBaseBank at $C000, runs ActByState0D2D_3CF there, then maps bank 9 back
; (Stage 08's overlay).
; HOW: TAM of MPR6, a call, then MapBank9AtC000_0D5A.
; Entry: X the object. Exit: X kept; no caller reads more.
RunStateTableInBank19_0D5A:
    .a8
    .i8
    CALL RunStateTableInBank19_0D5AMapBank
    jsr ActByState0D2D_3CF
    JUMP MapBank9AtC000_0D5A

; @original RunOtherStateTableInBank19_0D5A 70:AC6C
; WHAT IT DOES: Maps bank $19 past zRamBaseBank at $C000, runs ActByState0D2D_4D6 there, then maps bank 9 back
; (Stage 08's overlay).
; HOW: TAM of MPR6, a call, then MapBank9AtC000_0D5A.
; Entry: X the object. Exit: X kept; no caller reads more.
RunOtherStateTableInBank19_0D5A:
    .a8
    .i8
    CALL RunOtherStateTableInBank19_0D5AMapBank
    jsr ActByState0D2D_4D6
    JUMP MapBank9AtC000_0D5A

; @original BecomeKind9CLowOrByState0D5B 70:B0F6
; WHAT IT DOES: With OBJ_START_ARG not 0 and its Y $BC or more, turns the object into kind $9C in state 0; else
; runs the routine for its state (Stage 08's overlay).
; HOW: Two compares and two stores, or a jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code BecomeKind9CLowOrByState0D5BJumps 70:B11D 7 pick=B12B:StartFacingPlayerThenCheck,B152:AnimateThenCountToState3,B180:FacePlayerThenActByDistance0D5B,B212:SetSpeedFromPhaseTable,B269:FallFrameThenLand0D5B,B286:Frame5FallOrLand0D5B
BecomeKind9CLowOrByState0D5B:
    .a8
    .i8
    lda OBJ_START_ARG,x
    beq @at0
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y
    ply
    cmp #$BC
    bcc @at0
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BecomeKind9CLowOrByState0D5BJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original FacePlayerThenActByDistance0D5B 70:B180
; WHAT IT DOES: Turns the object to face the player, clears OBJ_WORK_D, runs ActByDistanceToPlayer0D5B and steps
; the state on (Stage 08's overlay).
; HOW: SideOfPlayer's bit 0 into OBJ_FACING_LEFT, a store, a call, INC.
; Entry: X the object. Exit: X kept; no caller reads more.
FacePlayerThenActByDistance0D5B:
    .a8
    .i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    stz OBJ_WORK_D,x
    CALL ActByDistanceToPlayer0D5B
    inc OBJ_STATE,x
    rts

; @original ActAndKeepAngleHistory0D5B 70:B2F4
; WHAT IT DOES: Runs State4WhenHit0D5B, FlashChainWhileInvuln0D5B and ActByState0D5B_356, then shifts a 128-byte
; history along by one and puts OBJ_WORK_D plus $70 at its start (Stage 08's overlay).
; HOW: Three calls, a copy loop down from $7F, an add and a store.
; Entry: X the object. Exit: X kept; no caller reads more.
; ActAndKeepAngleHistory0D5BHistory is RAM the stage writes (state name Stage08PartAngle-1): not a table.
ActAndKeepAngleHistory0D5B:
    .a8
    .i8
    CALL State4WhenHit0D5B
    jsr FlashChainWhileInvuln0D5B
    jsr ActByState0D5B_356
    ldy #$7F
@at0:
    lda Stage08PartAngle-1,y
    sta Stage08PartAngle,y
    dey
    bne @at0
    lda OBJ_WORK_D,x
    clc
    adc #$70
    sta Stage08PartAngle
    rts

; @original FlashChainWhileInvuln0D5B 70:B329
; WHAT IT DOES: In state 1, sets OBJ_WORK_J of the object and the nine slots after it to 2 while its
; invulnerability timer runs and to 0 otherwise, and halves OBJ_WORK_O when it took a damaging hit (Stage 08's
; overlay).
; HOW: A compare, a loop of ten stores, a compare of OBJ_HIT_TAKEN and LSR.
; Entry: X the object. Exit: X kept; ActAndKeepAngleHistory0D5B reads only X.
FlashChainWhileInvuln0D5B:
    .a8
    .i8
    lda OBJ_STATE,x
    cmp #$01
    bne @at0
    stz <zTemp00
    lda OBJ_INVULN_TIMER,x
    beq @at1
    lda #$02
    sta <zTemp00
@at1:
    txa
    tay
    lda #$0A
    sta <zTemp01
@at2:
    lda <zTemp00
    sta OBJ_WORK_J,y
    iny
    dec <zTemp01
    bne @at2
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    lsr OBJ_WORK_O,x
@at0:
    rts

; @original ActByState0D5B_356 70:B356
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept by each state's routine (StartNineParts0D5B, SwingChainThenPickRandom0D5B,
; StartKindA4Child0D5B, MoveChainThenBySubstate0D5B, DropChainThenFall0D5B); ActAndKeepAngleHistory0D5B reads only
; X.
; @disc code ActByState0D5B_356Jumps 70:B368 5 pick=B372:StartNineParts0D5B,B423:SwingChainThenPickRandom0D5B,B586:StartKindA4Child0D5B,B59A:MoveChainThenBySubstate0D5B,B698:DropChainThenFall0D5B
ActByState0D5B_356:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByState0D5B_356Jumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original SwingChainThenPickRandom0D5B 70:B423
; WHAT IT DOES: Runs NextStateByPattern0D5B, MoveChainOfNine0D5B, EaseWorkFToTarget0D5B and ScaleByRecordWords0D5B,
; adds the scaled word to the angle OBJ_WORK_D-E and the record's first word to OBJ_WORK_K-L; when that overflows,
; puts a random 0 to 3 in OBJ_WORK_M and clears OBJ_WORK_D, E, K and L (Stage 08's overlay).
; HOW: Four calls, two 16-bit adds, NextRandom and stores.
; Entry: X the object. Exit: X kept; no caller reads more.
SwingChainThenPickRandom0D5B:
    .a8
    .i8
    CALL NextStateByPattern0D5B
    CALL MoveChainOfNine0D5B
    CALL EaseWorkFToTarget0D5B
    CALL ScaleByRecordWords0D5B
    lda OBJ_WORK_E,x
    clc
    adc <SpriteFlipMask
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    adc <zPlaneRowsLeft
    sta OBJ_WORK_D,x
    lda OBJ_WORK_L,x
    clc
    adc <zSetUpColumnsLeft
    sta OBJ_WORK_L,x
    lda OBJ_WORK_K,x
    adc <zTransposeRowsLeft
    sta OBJ_WORK_K,x
    bcc @at0
    CALL VecNextRandom
    and #$03
    sta OBJ_WORK_M,x
    stz OBJ_WORK_D,x
    stz OBJ_WORK_E,x
    stz OBJ_WORK_K,x
    stz OBJ_WORK_L,x
@at0:
    rts

; @original AngleToPlayerFromNinthSlot0D5B 70:B478
; WHAT IT DOES: Gives the angle to the player from the slot nine after the object (Stage 08's overlay).
; HOW: X plus 9, AngleToPlayer, X back from zRichterObject.
; Entry: X the object. Exit: A the angle; X the object, read back from zClimbStepBefore, which AngleToPlayer (it
; clobbers zTemp00-03) leaves as stored.
AngleToPlayerFromNinthSlot0D5B:
    .a8
    .i8
    stx <zClimbStepBefore
    txa
    clc
    adc #$09
    tax
    CALL VecAngleToPlayer
    ldx <zClimbStepBefore
    rts

; @original MoveChainThenBySubstate0D5B 70:B59A
; WHAT IT DOES: Runs MoveChainOfNine0D5B and EaseWorkFToTarget0D5B, then the routine for the object's substate
; (Stage 08's overlay).
; HOW: Two calls, then a jump table by the substate. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code MoveChainThenBySubstate0D5BJumps 70:B5B2 5 pick=B5BC:AimChainIfPlayerBelow0D5B,B5EF:TurnAngleToZeroBy2_0D5B,B60D:AimChainAfterWait0D5B,B651:TurnTowardWorkH0D5B,B671:TurnToZeroThenState1_0D5B
MoveChainThenBySubstate0D5B:
    .a8
    .i8
    CALL MoveChainOfNine0D5B
    CALL EaseWorkFToTarget0D5B
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda MoveChainThenBySubstate0D5BJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original AimChainIfPlayerBelow0D5B 70:B5BC
; WHAT IT DOES: When the angle from the ninth slot to the player is $50 to $AF, puts the nine slots after the
; object in state 2, sets OBJ_WORK_I $60 and steps the substate on; else puts the object in state 1 (Stage 08's
; overlay).
; HOW: AngleToPlayerFromNinthSlot0D5B, two compares, the piece, stores.
; Entry: X the object. Exit: X kept; no caller reads more.
AimChainIfPlayerBelow0D5B:
    .a8
    .i8
    jsr AngleToPlayerFromNinthSlot0D5B
    cmp #$50
    bcc @at0
    cmp #$B0
    bcs @at0
    jsr ChainToState2_0D5B
    lda #$60
    sta OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
    rts
@at0:
    lda #$01
    sta OBJ_STATE,x
    rts

; @original ChainToState2_0D5B 70:B5D9
; WHAT IT DOES: Puts the nine slots after the object in state 2, substate 0 (Stage 08's overlay).
; HOW: A loop of two stores.
; Entry: X the object. Exit: X kept; AimChainIfPlayerBelow0D5B reads only X.
ChainToState2_0D5B:
    .a8
    .i8
    txa
    tay
    iny
    lda #$09
    sta <zTemp01
@at0:
    lda #$02
    sta OBJ_STATE,y
    CLA_KEEP
    sta OBJ_SUBSTATE,y
    iny
    dec <zTemp01
    bne @at0
    rts

; @original TurnAngleToZeroBy2_0D5B 70:B5EF
; WHAT IT DOES: Counts OBJ_WORK_I down and turns the angle OBJ_WORK_D by 2 toward 0, keeping it even; on reaching 0
; the substate steps on (Stage 08's overlay).
; HOW: DEC, TurnAngleToward, AND #$FE, a compare, INC.
; Entry: X the object. Exit: X kept; no caller reads more.
TurnAngleToZeroBy2_0D5B:
    .a8
    .i8
    dec OBJ_WORK_I,x
    stz <zTemp02
    lda #$02
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FE
    sta OBJ_WORK_D,x
    cmp <zTemp02
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original AimChainAfterWait0D5B 70:B60D
; WHAT IT DOES: Counts OBJ_WORK_I down; at zero aims the chain at the player (AimChainAtPlayer0D5B), plays sound
; $C3, sets OBJ_WORK_I $30 and steps the substate on (Stage 08's overlay).
; HOW: DEC, a call, SoundCommand, stores, INC.
; Entry: X the object. Exit: X kept; no caller reads more.
AimChainAfterWait0D5B:
    .a8
    .i8
    dec OBJ_WORK_I,x
    bne @at0
    jsr AimChainAtPlayer0D5B
    lda #$C3
    CALL VecSoundCommand
    lda #$30
    sta OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original AimChainAtPlayer0D5B 70:B623
; WHAT IT DOES: Puts the angle from the ninth slot to the player, held to $50 to $B0 and rounded down to a multiple
; of 8, in OBJ_WORK_H of the object and of the nine slots after it (Stage 08's overlay).
; HOW: AngleToPlayerFromNinthSlot0D5B, the clamp piece, AND #$F8, a loop of stores.
; Entry: X the object. Exit: X kept; Y the slot after the ninth part (returned: AimChainAfterWait0D5B hands it to
; SoundCommand).
AimChainAtPlayer0D5B:
    .a8
    .i8
    jsr AngleToPlayerFromNinthSlot0D5B
    jsr ClampAngle50ToB0_0D5B
    and #$F8
    sta OBJ_WORK_H,x
    sta <zTemp00
    txa
    tay
    iny
    lda #$09
    sta <zTemp01
@at0:
    lda <zTemp00
    sta OBJ_WORK_H,y
    iny
    dec <zTemp01
    bne @at0
    rts

; @original ClampAngle50ToB0_0D5B 70:B642
; WHAT IT DOES: Holds the angle in A to $50 to $B0 (Stage 08's overlay).
; HOW: Two compares.
; Entry: A the angle. Exit: A the angle held to $50 to $B0 (returned); AimChainAtPlayer0D5B reads only A.
ClampAngle50ToB0_0D5B:
    .a8
    .i8
    cmp #$50
    bcc @at0
    cmp #$B0
    bcs @at1
    rts
@at0:
    lda #$50
    rts
@at1:
    lda #$B0
    rts

; @original TurnToZeroThenState1_0D5B 70:B671
; WHAT IT DOES: Turns the angle OBJ_WORK_D by 8 toward 0; on reaching it puts the object in state 1, substate 0,
; with OBJ_WORK_E, K and L cleared (Stage 08's overlay).
; HOW: TurnAngleToward, a compare, stores.
; Entry: X the object. Exit: X kept; no caller reads more.
TurnToZeroThenState1_0D5B:
    .a8
    .i8
    stz <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    cmp <zTemp02
    bne @at0
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_WORK_E,x
    stz OBJ_WORK_K,x
    stz OBJ_WORK_L,x
@at0:
    rts

; @original DropChainThenFall0D5B 70:B698
; WHAT IT DOES: In substate 0 puts the nine slots after the object in state 3 with its OBJ_START_ARG in their
; OBJ_WORK_L, gives it frame 6, OBJ_WORK_O $60, no hit box, no X speed and a Y speed of -4, and steps the substate
; on; later counts OBJ_WORK_O down, clearing it at zero, and meanwhile runs SpawnKind9COnBeat0D5B and falls under
; gravity (Stage 08's overlay).
; HOW: The piece and stores; or DEC, ClearObject, a call, ApplyGravityUnlimited and ApplyVelocity. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
DropChainThenFall0D5B:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    bne @at0
    jsr ChainToState3_0D5B
    lda #$06
    sta OBJ_FRAME,x
    lda #$60
    sta OBJ_WORK_O,x
    stz OBJ_HITBOX_ON,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VX,x
    lda #$FC00
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_SUBSTATE,x
    rts
@at0:
    dec OBJ_WORK_O,x
    bne @at1
    JUMP VecClearObject
@at1:
    CALL SpawnKind9COnBeat0D5B
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original ChainToState3_0D5B 70:B6D0
; WHAT IT DOES: Puts the nine slots after the object in state 3, substate 0, each with the object's OBJ_START_ARG
; in its OBJ_WORK_L (Stage 08's overlay).
; HOW: A loop of three stores.
; Entry: X the object. Exit: X kept; DropChainThenFall0D5B reads only X.
ChainToState3_0D5B:
    .a8
    .i8
    txa
    tay
    iny
    lda #$09
    sta <zTemp01
@at0:
    lda #$03
    sta OBJ_STATE,y
    lda OBJ_START_ARG,x
    sta OBJ_WORK_L,y
    CLA_KEEP
    sta OBJ_SUBSTATE,y
    iny
    dec <zTemp01
    bne @at0
    rts

; @original ActByState0D5B_715 70:B715
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByState0D5B_715Jumps 70:B727 4 pick=B72F:StartWithHitBox82_0D5B,B738:AimPartFromBuffer0D5B,B76E:MoveThenBySubstate0D5B,B819:ActBySubstate0D5C_019
ActByState0D5B_715:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByState0D5B_715Jumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original TurnToAimThenState1_0D5B 70:B7F1
; WHAT IT DOES: Turns the angle OBJ_WORK_D by 8 toward OBJ_WORK_H and counts OBJ_WORK_I down; at zero clears
; OBJ_WORK_J and OBJ_WORK_G and puts the object in state 1, substate 0 (Stage 08's overlay).
; HOW: TurnAngleToward, DEC, stores.
; Entry: X the object. Exit: X kept; no caller reads more.
TurnToAimThenState1_0D5B:
    .a8
    .i8
    lda OBJ_WORK_H,x
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    dec OBJ_WORK_I,x
    bne @at0
    stz OBJ_WORK_J,x
    stz OBJ_WORK_G,x
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original ActBySubstate0D5C_019 70:B819
; WHAT IT DOES: Runs the routine for the object's substate (Stage 08's overlay).
; HOW: A jump table by the substate. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActBySubstate0D5C_019Jumps 70:B82B 3 pick=B831:LaunchByStep0D5C,B882:FallToFloorOrClear0D5C,B89A:BlinkThenRise0D5C
ActBySubstate0D5C_019:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActBySubstate0D5C_019Jumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original FallToFloorOrClear0D5C 70:B882
; WHAT IT DOES: Clears the object once its Y high byte is not 0; else falls and lands with probe height 0, and on
; landing sets OBJ_WORK_M $20 and steps the substate on (Stage 08's overlay).
; HOW: A test, ClearObject or StopOnLanding, a store and INC.
; Entry: X the object; Y as the caller left it, StopOnLanding's column; StopOnLanding does not read the C it is
; given. Exit: X kept; no caller reads more.
FallToFloorOrClear0D5C:
    .a8
    .i8
    phy
    SLOT_Y2
    lda OBJ_Y+1,y
    YKEEP
    beq @at0
    JUMP VecClearObject
@at0:
    lda #$00
    CALL VecStopOnLanding
    bcc @at1
    lda #$20
    sta OBJ_WORK_M,x
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original StartWithCounts8And9_0D5C 70:B905
; WHAT IT DOES: Starts the object from its record with OBJ_WORK_F 8 and OBJ_WORK_E 9 (Stage 08's overlay).
; HOW: LoadObjectRecord and two stores.
; Entry: X the object. Exit: X kept; no caller reads more.
StartWithCounts8And9_0D5C:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$08
    sta OBJ_WORK_F,x
    lda #$09
    sta OBJ_WORK_E,x
    rts

; @original ActBySubstate0D5C_275 70:BA75
; WHAT IT DOES: Runs the routine for the object's substate (Stage 08's overlay).
; HOW: A jump table by the substate. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActBySubstate0D5C_275Jumps 70:BA87 2 pick=BA8B:TurnBackPastColumn0D5C,BAB0:BounceThreeTimes0D5C
ActBySubstate0D5C_275:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActBySubstate0D5C_275Jumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original ActByState0D5C_3ED 70:BBED
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByState0D5C_3EDJumps 70:BBFF 3 pick=BC05:StartFromRecord0D5C,BC09:RideLeaderThenRelease0D5C,BC33:SwingAndSpeedUp0D5C
ActByState0D5C_3ED:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByState0D5C_3EDJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original StartFromRecord0D5C 70:BC05
; WHAT IT DOES: Starts the object from its record (Stage 08's overlay).
; HOW: LoadObjectRecord.
; Entry: X the object. Exit: X kept; no caller reads more.
StartFromRecord0D5C:
    .a8
    .i8
    CALL VecLoadObjectRecord
    rts

; @original StartFromRecordInState0_0D5C 70:BD1C
; WHAT IT DOES: In state 0, starts the object from its record (Stage 08's overlay).
; HOW: A test and LoadObjectRecord.
; Entry: X the object. Exit: X kept; no caller reads more.
StartFromRecordInState0_0D5C:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
@at0:
    rts

; @original ActByState0D5C_542 70:BD42
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByState0D5C_542Jumps 70:BD54 7 pick=BDB3:BuildChainOfKindBA0D5C,BEBF:CountAngleUpTo0E_0D5C,BEAC:CountAngleDownTo72_0D5C,BE96:CountAngleUp0D5C,BE82:CountAngleDown0D5C,BE61:TurnUpUntilHit0D5C,BE46:TurnDownUntilHit0D5C
ActByState0D5C_542:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByState0D5C_542Jumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original ActAndThrowPartBelow0D5D 71:C3A9
; WHAT IT DOES: Steps OBJ_WORK_G, runs FacePlayerInStates0D5D, StartDeathFall0D5D, HitBoxWidthByFrame0D5D and
; ActByState0D5D_45C; then, when the slot below holds kind $38 in a state below 2, puts it at the object's place
; with the object's facing and the X and Y speeds a table gives by the object's frame less $1E (X turned round when
; facing left), and moves it once (Stage 08's overlay).
; HOW: INC, four calls, compares of the slot below, CopyObjectPlace, a pair read by twice the frame less $1E, a
; negate, ApplyVelocity on that slot.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes ActAndThrowPartBelow0D5DSpeeds 71:C8E4 32
ActAndThrowPartBelow0D5D:
    .a8
    .i8
    inc OBJ_WORK_G,x
    CALL FacePlayerInStates0D5D
    jsr StartDeathFall0D5D
    CALL HitBoxWidthByFrame0D5D
    jsr ActByState0D5D_45C
    lda OBJ_KIND-1,x
    cmp #$38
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
    sbc #$1E
    asl a
    tax
    lda ActAndThrowPartBelow0D5DSpeeds,x
    YDBL
    sta OBJ_VX+1,y
    lda ActAndThrowPartBelow0D5DSpeeds+1,x
    sta OBJ_VY+1,y
    ply
    ldx <zClimbStepBefore
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT-1,x
    beq @at1
    YDBL
    lda OBJ_VX+1,y
    eor #$FF
    inc a
    sta OBJ_VX+1,y
    YKEEP
@at1:
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
@at0:
    rts

; @original StartDeathFall0D5D 71:C412
; WHAT IT DOES: Once the object is dead (OBJ_HIT_STATUS bit 7) outside state 5, turns its hit box off, clears the
; slot below it, restarts its animation, and puts it in state 5 with no X speed, a Y speed of -$1C0 and OBJ_WORK_D
; $40 (Stage 08's overlay).
; HOW: A compare, a test, ClearObjectInY on X less 1, stores. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; ActAndThrowPartBelow0D5D reads only X.
StartDeathFall0D5D:
    .a8
    .i8
    lda OBJ_STATE,x
    cmp #$05
    beq @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    stz OBJ_HITBOX_ON,x
    txa
    tay
    dey
    CALL VecClearObjectInY
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VX,x
    lda #$FE40
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$40
    sta OBJ_WORK_D,x
    lda #$05
    sta OBJ_STATE,x
@at0:
    rts

; @original ActByState0D5D_45C 71:C45C
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept by each state's routine (StartWithKind38Below0D5D, LandThenNextState0D5D,
; WalkForwardUntilNear0D5D, WalkBackUntilFar0D5D, ActBySubstate0D5D, BounceAndShootThenClear0D5D);
; ActAndThrowPartBelow0D5D reads only X.
; @disc code ActByState0D5D_45CJumps 71:C46E 6 pick=C47A:StartWithKind38Below0D5D,C4A2:LandThenNextState0D5D,C4AD:WalkForwardUntilNear0D5D,C546:WalkBackUntilFar0D5D,C563:ActBySubstate0D5D,C6CD:BounceAndShootThenClear0D5D
ActByState0D5D_45C:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByState0D5D_45CJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original LandThenNextState0D5D 71:C4A2
; WHAT IT DOES: Falls and lands with probe height 6; on landing steps the state on (Stage 08's overlay).
; HOW: StopOnLanding and INC.
; Entry: X the object; Y as the caller left it, StopOnLanding's column; StopOnLanding does not read the C it is
; given. Exit: X kept; no caller reads more.
LandThenNextState0D5D:
    .a8
    .i8
    lda #$06
    CALL VecStopOnLanding
    bcc @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original WalkForwardUntilNear0D5D 71:C4AD
; WHAT IT DOES: Walks the way it faces (WalkBySpeedIndex0D5D with OBJ_WORK_F its facing); while waiting on its
; pattern (WaitThenStepPattern0D5D C clear), goes to state 3 once the player is less than $4E away (Stage 08's
; overlay).
; HOW: A call, a store, a call, DistanceXToPlayer and a compare.
; Entry: X the object. Exit: X kept; no caller reads more.
WalkForwardUntilNear0D5D:
    .a8
    .i8
    CALL WalkBySpeedIndex0D5D
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_F,x
    CALL WaitThenStepPattern0D5D
    bcs @at0
    CALL VecDistanceXToPlayer
    cmp #$4E
    bcs @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original WalkBackUntilFar0D5D 71:C546
; WHAT IT DOES: Walks against the way it faces (WalkBySpeedIndex0D5D with OBJ_WORK_F its facing flipped); while
; waiting on its pattern (WaitThenStepPattern0D5D C clear), goes to state 2 once the player is $64 or more away
; (Stage 08's overlay).
; HOW: A call, an EOR and a store, a call, DistanceXToPlayer and a compare.
; Entry: X the object. Exit: X kept; no caller reads more.
WalkBackUntilFar0D5D:
    .a8
    .i8
    CALL WalkBySpeedIndex0D5D
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_F,x
    CALL WaitThenStepPattern0D5D
    bcs @at0
    CALL VecDistanceXToPlayer
    cmp #$64
    bcc @at0
    lda #$02
    sta OBJ_STATE,x
@at0:
    rts

; @original ActBySubstate0D5D 71:C563
; WHAT IT DOES: Runs the routine for the object's substate (Stage 08's overlay).
; HOW: A jump table by the substate. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept by each substate's routine; ActAndThrowPartBelow0D5D reads only X.
; @disc code ActBySubstate0D5DJumps 71:C575 5 pick=C57F:PickMoveByPattern0D5D,C5ED:PlayListC60FAndShoot0D5D,C640:PlayListC653AndShoot0D5D,C65E:PlayListC671AndShoot0D5D,C680:WalkByFacing0D5D
ActBySubstate0D5D:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActBySubstate0D5DJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original PlayListC60FAndShoot0D5D 71:C5ED
; WHAT IT DOES: Plays the frame list at $C60F; when it ends restarts in state 3 (RestartInState3_0D5D), and when
; the frame changes runs ShootKind37AtStep5_0D5D (Stage 08's overlay).
; HOW: StepObjectFrames, then a jump or the piece. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
PlayListC60FAndShoot0D5D:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_C60F)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @s1
    JUMP RestartInState3_0D5D
@s1:
    bcc @at0
    jmp ShootKind37AtStep5_0D5D
@at0:
    rts

; @original ShootKind37AtStep5_0D5D 71:C61C
; WHAT IT DOES: At step 5 of the object's frame list, plays sound 6 and starts an object of kind $37 at its place
; in a free slot from $30, with its facing and the substate less 1 in OBJ_WORK_E (Stage 08's overlay).
; HOW: A compare, SoundCommand, FindFreeSlotFrom30, StartObjectAtPlace, stores.
; Entry: X the object; Y as the frame step left it, which SoundCommand keeps. Exit: X kept; no caller reads more.
ShootKind37AtStep5_0D5D:
    .a8
    .i8
    lda OBJ_ANIM_STEP,x
    cmp #$05
    bne @at0
    lda #$06
    CALL VecSoundCommand
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$37
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda OBJ_SUBSTATE,x
    dec a
    sta OBJ_WORK_E,y
@at0:
    rts

; @original PlayListC653AndShoot0D5D 71:C640
; WHAT IT DOES: Plays the frame list at $C653; when it ends restarts in state 3 (RestartInState3_0D5D), and when
; the frame changes runs ShootKind37AtStep5_0D5D (Stage 08's overlay).
; HOW: StepObjectFrames, then a jump or the piece. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
PlayListC653AndShoot0D5D:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_C653)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @s2
    JUMP RestartInState3_0D5D
@s2:
    bcc @at0
    jmp ShootKind37AtStep5_0D5D
@at0:
    rts

; @original PlayListC671AndShoot0D5D 71:C65E
; WHAT IT DOES: Plays the frame list at $C671; when it ends restarts in state 3 (RestartInState3_0D5D), and when
; the frame changes runs ShootKind37AtStep5_0D5D (Stage 08's overlay).
; HOW: StepObjectFrames, then a jump or the piece. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
PlayListC671AndShoot0D5D:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_71_C671)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @s3
    JUMP RestartInState3_0D5D
@s3:
    bcc @at0
    jmp ShootKind37AtStep5_0D5D
@at0:
    rts

; @disc bytes AnimList_C71B 71:C71B 9
; @original BounceAndShootThenClear0D5D 71:C6CD
; WHAT IT DOES: Plays the frame list at $C71B and counts OBJ_WORK_D down, clearing the object at zero; else runs
; ShootKind9COnCount0D5D and falls with probe height 6, and on landing with frame $38 bounces at the Y speed a
; table gives by OBJ_WORK_H, which steps on up to 6 (Stage 08's overlay).
; HOW: StepObjectFrames, DEC, ClearObject, a call, StopOnLanding, a compare, a word table read, INC.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes BounceAndShootThenClear0D5DSpeeds 71:C70D 16
BounceAndShootThenClear0D5D:
    .a8
    .i8
    lda #>AnimList_C71B
    sta <zTemp11
    lda #<AnimList_C71B
    sta <zTemp10
    CALL VecStepObjectFrames
    dec OBJ_WORK_D,x
    bne @at0
    JUMP VecClearObject
@at0:
    CALL ShootKind9COnCount0D5D
    lda #$06
    CALL VecStopOnLanding
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$38
    bne @at1
    lda OBJ_WORK_H,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda BounceAndShootThenClear0D5DSpeeds,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda OBJ_WORK_H,x
    cmp #$06
    beq @at1
    inc OBJ_WORK_H,x
@at1:
    rts

; @original ActByState0D5D_776 71:C776
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByState0D5D_776Jumps 71:C788 4 pick=C790:StartWithSpeedByWorkE0D5D,C817:FlyListOrFall0D5E,C858:SpeedXToTarget0D5E,C898:FlyWithList0D5E
ActByState0D5D_776:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByState0D5D_776Jumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original StartWithSpeedByWorkE0D5D 71:C790
; WHAT IT DOES: Starts the object from its record, runs MoveByDirectionIndex0D5D and sets OBJ_WORK_F $48; with
; OBJ_WORK_E not 2 gives it the X speed a table gives by OBJ_WORK_E and no Y speed, and with 2 the X speed a table
; gives by the player's distance over 32 and a Y speed of -5; facing left, the X speed is turned round and
; OBJ_WORK_D set 1 (Stage 08's overlay).
; HOW: LoadObjectRecord, a call, word table reads, DistanceXToPlayer and LSRs, NegateVelocityX.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes StartWithSpeedByWorkE0D5DSpeeds 71:C7E1 4
; @disc bytes StartWithSpeedByWorkE0D5DLeapSpeeds 71:C7E5 16
StartWithSpeedByWorkE0D5D:
    .a8
    .i8
    CALL VecLoadObjectRecord
    CALL MoveByDirectionIndex0D5D
    lda #$48
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    cmp #$02
    beq @at0
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StartWithSpeedByWorkE0D5DSpeeds,y
    sta OBJ_VX,x
    stz OBJ_VY,x
    sep #$20
    .a8
    plx
@at2:
    lda OBJ_FACING_LEFT,x
    beq @at1
    CALL VecNegateVelocityX
    lda #$01
    sta OBJ_WORK_D,x
@at1:
    rts
@at0:
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StartWithSpeedByWorkE0D5DLeapSpeeds,y
    sta OBJ_VX,x                ; the leap's X speed, one word from the table
    sep #$20
    .a8
    lda #$FB
    sta OBJ_VY+1,x              ; the Y speed's high byte alone (byte data)
    plx
    bra @at2

; @original ActByState0D5E_0A6 71:C8A6
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByState0D5E_0A6Jumps 71:C8B8 4 pick=40D2:VecLoadObjectRecord,C8C0:NoRoutine08_C8C0,C912:LeapByNextFacing0D5E,C926:FallUnderGravity0D5E
ActByState0D5E_0A6:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByState0D5E_0A6Jumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original FallUnderGravity0D5E 71:C926
; WHAT IT DOES: Falls under gravity and moves by its speed (Stage 08's overlay).
; HOW: ApplyGravityUnlimited and ApplyVelocity.
; Entry: X the object. Exit: X kept; no caller reads more.
FallUnderGravity0D5E:
    .a8
    .i8
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original WalkTowardUntilNear0D5E 71:C975
; WHAT IT DOES: Walks (WalkWhileFrameChangesC) with OBJ_WORK_E the side of the player, goes to state 3 once the
; player is less than $4C away, then checks the ground ahead (TurnAtLedgeOrWall0D5E) (Stage 08's overlay).
; HOW: A call, SideOfPlayer, DistanceXToPlayer and a compare, then the piece.
; Entry: X the object. Exit: X kept; no caller reads more.
WalkTowardUntilNear0D5E:
    .a8
    .i8
    CALL WalkWhileFrameChangesC
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$4C
    bcs @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    jmp TurnAtLedgeOrWall0D5E

; @original TurnAtLedgeOrWall0D5E 71:CA1F
; WHAT IT DOES: Probes the floor; unless all three columns have floor, or when a wall probe finds a wall (then also
; flipping OBJ_WORK_E), restarts the animation in state 5, substate 0; otherwise counts OBJ_WORK_D down and at zero
; restarts the animation in state 4 (Stage 08's overlay).
; HOW: ProbeTerrain request 9, an AND of the three TileHit bytes, ProbeTerrain request $22, stores or DEC.
; Entry: X the object; Y and C as the caller left them, the first probe's column and carry. Exit: X kept; no
; caller reads more.
TurnAtLedgeOrWall0D5E:
    .a8
    .i8
    lda #$0A
    sta <SpriteFlipMask
    lda #$09
    CALL VecProbeTerrain
    lda TileHit
    and TileDepthX-3
    and TileDepthX-2
    and #$01
    beq @at0
    lda #$0A
    sta <SpriteFlipMask
    lda #$22
    CALL VecProbeTerrain
    and #$02
    beq @at1
    lda OBJ_WORK_E,x
    eor #$01
    sta OBJ_WORK_E,x
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    lda #$05
    sta OBJ_STATE,x
    rts
@at1:
    dec OBJ_WORK_D,x
    bne @at2
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
@at2:
    rts

; @original WalkAwayUntilFar0D5E 71:CA6A
; WHAT IT DOES: Walks (WalkWhileFrameChangesC) with OBJ_WORK_E away from the player, goes to state 2 once the
; player is $6C or more away, then checks the ground ahead (TurnAtLedgeOrWall0D5E) (Stage 08's overlay).
; HOW: A call, SideOfPlayer flipped, DistanceXToPlayer and a compare, then the piece.
; Entry: X the object. Exit: X kept; no caller reads more.
WalkAwayUntilFar0D5E:
    .a8
    .i8
    CALL WalkWhileFrameChangesC
    CALL VecSideOfPlayer
    and #$01
    eor #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$6C
    bcc @at0
    lda #$02
    sta OBJ_STATE,x
@at0:
    jmp TurnAtLedgeOrWall0D5E

; @original ActBySubstate0D5E 71:CACB
; WHAT IT DOES: Runs the routine for the object's substate (Stage 08's overlay).
; HOW: A jump table by the substate. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActBySubstate0D5EJumps 71:CADD 3 pick=CAE3:JumpAfterList0D5E,CB16:LandThenSubstate0D5E,CB21:ListThenState3_0D5E
ActBySubstate0D5E:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActBySubstate0D5EJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original ActByStateAfterStruckCheck0D5E 71:CC5D
; WHAT IT DOES: Steps OBJ_WORK_D, runs State5WhenStruck0D5E, then the routine for the object's state (Stage 08's
; overlay).
; HOW: INC, a call, then a jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object; Y as the caller left it, which State5WhenStruck0D5E hands on. Exit: X kept; no caller reads
; more.
; @disc code ActByStateAfterStruckCheck0D5EJumps 71:CC75 6 pick=CCB0:StartWithFrameByNextKind,CCC9:WakeWhenPlayerNear0D5E,CCEC:AnimateByKindThenNextState,CD3B:WalkForwardUntilClose0D5E,CDDA:WalkBackUntilAway0D5E,CE01:ListThenArm0D5E
ActByStateAfterStruckCheck0D5E:
    .a8
    .i8
    inc OBJ_WORK_D,x
    CALL State5WhenStruck0D5E
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByStateAfterStruckCheck0D5EJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original WalkForwardUntilClose0D5E 71:CD3B
; WHAT IT DOES: Walks (WalkOnFloorOrFall0D5E) the way it faces; every $40 counts of OBJ_WORK_D turns to face the
; player and goes to state 4 when it is less than 8 away (Stage 08's overlay).
; HOW: A call, a store, a test of OBJ_WORK_D's low six bits, SideOfPlayer, DistanceXToPlayer and a compare.
; Entry: X the object; Y and C as the caller left them, which reach the probe. Exit: X kept; no caller reads more.
WalkForwardUntilClose0D5E:
    .a8
    .i8
    CALL WalkOnFloorOrFall0D5E
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_F,x
    lda OBJ_WORK_D,x
    and #$3F
    bne @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    CALL VecDistanceXToPlayer
    cmp #$08
    bcs @at0
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @original WalkBackUntilAway0D5E 71:CDDA
; WHAT IT DOES: Walks (WalkOnFloorOrFall0D5E) against the way it faces; every $40 counts of OBJ_WORK_D turns to
; face the player and goes to state 3 when it is $30 or more away (Stage 08's overlay).
; HOW: A call, an EOR and a store, a test of OBJ_WORK_D's low six bits, SideOfPlayer, DistanceXToPlayer and a
; compare.
; Entry: X the object; Y and C as the caller left them, which reach the probe. Exit: X kept; no caller reads more.
WalkBackUntilAway0D5E:
    .a8
    .i8
    CALL WalkOnFloorOrFall0D5E
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_F,x
    lda OBJ_WORK_D,x
    and #$3F
    bne @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    CALL VecDistanceXToPlayer
    cmp #$30
    bcc @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original RoamAndKeepSpeedHistory0D5E 71:CF2E
; WHAT IT DOES: Runs StartOrRoamNearPlayer0D5E, then shifts $3F bytes of four speed histories along by one from the
; place a table gives by OBJ_START_ARG, and puts its X and Y speeds at their start (Stage 08's overlay).
; HOW: A call, a copy loop of four buffers, a table read less $3F and four stores.
; Entry: X the object. Exit: X kept; no caller reads more.
; RoamAndKeepSpeedHistory0D5EVxHi is RAM the stage writes (state name Stage08SpeedXHi-1): not a table.
; RoamAndKeepSpeedHistory0D5EVxLo is RAM the stage writes (state name Stage08SpeedXLo-1): not a table.
; RoamAndKeepSpeedHistory0D5EVyHi is RAM the stage writes (state name Stage08SpeedYHi-1): not a table.
; RoamAndKeepSpeedHistory0D5EVyLo is RAM the stage writes (state name Stage08SpeedYLo-1): not a table.
; @disc bytes RoamAndKeepSpeedHistory0D5EBases 71:CF7C 16
RoamAndKeepSpeedHistory0D5E:
    .a8
    .i8
    CALL StartOrRoamNearPlayer0D5E
    lda #$3F
    sta <zTemp00
    ldy OBJ_START_ARG,x
    lda RoamAndKeepSpeedHistory0D5EBases,y
    tay
@at0:
    lda Stage08SpeedXHi-1,y
    sta Stage08SpeedXHi,y
    lda Stage08SpeedXLo-1,y
    sta Stage08SpeedXLo,y
    lda Stage08SpeedYHi-1,y
    sta Stage08SpeedYHi,y
    lda Stage08SpeedYLo-1,y
    sta Stage08SpeedYLo,y
    dey
    dec <zTemp00
    bne @at0
    ldy OBJ_START_ARG,x
    lda RoamAndKeepSpeedHistory0D5EBases,y
    sec
    sbc #$3F
    tay
    phy
    SLOT_Y2
    lda OBJ_VX+1,y
    YKEEP
    sta Stage08SpeedXHi,y
    phy
    SLOT_Y2
    lda OBJ_VX,y
    YKEEP
    sta Stage08SpeedXLo,y
    phy
    SLOT_Y2
    lda OBJ_VY+1,y
    YKEEP
    sta Stage08SpeedYHi,y
    phy
    SLOT_Y2
    lda OBJ_VY,y
    YKEEP
    sta Stage08SpeedYLo,y
    rts

; @original ActByState0D5F_083 71:D083
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByState0D5F_083Jumps 71:D095 3 pick=40D2:VecLoadObjectRecord,D09B:MoveByOwnerBuffers0D5F,D0EF:CountThenKind9B0D5F
ActByState0D5F_083:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByState0D5F_083Jumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original BlockActUnlessSlowed0D5F 71:D17A
; WHAT IT DOES: Bars or carries the player as a block $14 wide and $20 high, goes to state 4 once dead, and unless
; the frame is skipped by the time-slowing, runs FallWithLowerProbe0D5F, HitBoxXByFrame0D5F and the routine for its
; state (Stage 08's overlay).
; HOW: Three pieces, two calls, then a jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object; Y as the caller left it, which ContactWithPlayer and SkipFrameWhenSlowed0D5F may change
; before FallWithLowerProbe0D5F probes with it. Exit: X kept; no caller reads more.
; @disc code BlockActUnlessSlowed0D5FJumps 71:D19E 5 pick=D279:StartWithKind52Followers0D5F,D328:CountBothWaits0D5F,D389:AlternateListThenState1_0D5F,D3BE:ActBySubstate0D5F,D4E5:RenumberKind52ThenClear0D5F
BlockActUnlessSlowed0D5F:
    .a8
    .i8
    jsr BlockContact14By20_0D5F
    jsr State4WhenDead0D5F
    jsr SkipFrameWhenSlowed0D5F
    bcc @at0
    rts
@at0:
    CALL FallWithLowerProbe0D5F
    CALL HitBoxXByFrame0D5F
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BlockActUnlessSlowed0D5FJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original BlockContact14By20_0D5F 71:D1A8
; WHAT IT DOES: Tests the object as a block $14 wide and $20 high against the player (ContactWithPlayer) (Stage
; 08's overlay).
; HOW: Two stores, then a jump.
; Entry: X the object. Exit: as ContactWithPlayer: C set when the player stands on it (returned).
BlockContact14By20_0D5F:
    .a8
    .i8
    lda #$14
    sta <zTemp08
    lda #$20
    sta <zTemp09
    JUMP ContactWithPlayer

; @original State4WhenDead0D5F 71:D1B3
; WHAT IT DOES: Once the object is dead (OBJ_HIT_STATUS bit 7) outside state 4, restarts its animation in state 4
; (Stage 08's overlay).
; HOW: A compare, a test, stores.
; Entry: X the object. Exit: X and Y kept; BlockActUnlessSlowed0D5F reads only X and Y.
State4WhenDead0D5F:
    .a8
    .i8
    lda OBJ_STATE,x
    cmp #$04
    beq @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @original SkipFrameWhenSlowed0D5F 71:D1CD
; WHAT IT DOES: In states other than 0 and 4 with TimeSlowMode on, decides whether this frame is skipped from the
; pattern byte for zWaveCounter's low three bits, row $18 of one table in mode 2 and of the other otherwise (Stage
; 08's overlay).
; HOW: Compares of the state and the mode; a table read by $18 plus the count.
; Entry: X the object; Y as the caller left it. Exit: C set when the frame is skipped, else C clear (returned); Y
; the pattern's index when time is slowed in a state other than 0 and 4, else kept (through *y).
; @disc bytes SkipFrameWhenSlowed0D5FMode1 70:A146 32
; @disc bytes SkipFrameWhenSlowed0D5FMode2 70:A166 32
SkipFrameWhenSlowed0D5F:
    .a8
    .i8
    lda OBJ_STATE,x
    beq @at0
    cmp #$04
    beq @at0
    lda TimeSlowMode
    beq @at0
    cmp #$02
    bne @at1
    lda <zWaveCounter
    and #$07
    clc
    adc #$18
    tay
    lda SkipFrameWhenSlowed0D5FMode2,y
    beq @at0
@at2:
    sec
    rts
@at1:
    lda <zWaveCounter
    and #$07
    clc
    adc #$18
    tay
    lda SkipFrameWhenSlowed0D5FMode1,y
    bne @at2
@at0:
    clc
    rts

; @original StartWithKind52Followers0D5F 71:D279
; WHAT IT DOES: Starts the object from its record; with OBJ_START_ARG not negative, starts that many objects of
; kind $52 at its place in the slots after it, with OBJ_START_ARG $81 up, the object's slot in OBJ_WORK_M and its
; slot plus the count in OBJ_WORK_N; then faces it by OBJ_START_ARG bit 0 and runs ShiftOnceByArg0D5F,
; RandomWaitDE0D5F and RandomWordFG0D5F (Stage 08's overlay).
; HOW: LoadObjectRecord, a loop of ClearObjectInY and StartObjectAtPlace counting OBJ_START_ARG down, an AND and
; EOR, three calls.
; Entry: X the object. Exit: X kept; no caller reads more.
StartWithKind52Followers0D5F:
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
    lda #$52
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
    CALL ShiftOnceByArg0D5F
    CALL RandomWaitDE0D5F
    CALL RandomWordFG0D5F
    rts

; @original CountBothWaits0D5F 71:D328
; WHAT IT DOES: Runs CountWaitThenState2_0D5F and CountWaitThenState3_0D5F (Stage 08's overlay).
; HOW: Two calls.
; Entry: X the object. Exit: X kept; no caller reads more.
CountBothWaits0D5F:
    .a8
    .i8
    jsr CountWaitThenState2_0D5F
    jsr CountWaitThenState3_0D5F
    rts

; @original CountWaitThenState2_0D5F 71:D32F
; WHAT IT DOES: Counts the 16-bit OBJ_WORK_D-E down; at zero takes a new random wait (RandomWaitDE0D5F) and
; restarts the animation in state 2 (Stage 08's overlay).
; HOW: An ORA test, a call and stores, or a 16-bit subtract.
; Entry: X the object. Exit: X kept; CountBothWaits0D5F reads only X.
CountWaitThenState2_0D5F:
    .a8
    .i8
    lda OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    bne @at0
    CALL RandomWaitDE0D5F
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

; @original CountWaitThenState3_0D5F 71:D358
; WHAT IT DOES: While the object's X high byte is 0, counts the 16-bit OBJ_WORK_F-G down; at zero takes a new
; random word (RandomWordFG0D5F) and restarts the animation in state 3, substate 0 (Stage 08's overlay).
; HOW: A test, an ORA test, a call and stores, or a 16-bit subtract.
; Entry: X the object. Exit: X kept; CountBothWaits0D5F reads only X.
CountWaitThenState3_0D5F:
    .a8
    .i8
    phy
    SLOT_Y2
    lda OBJ_X+1,y
    YKEEP
    bne @at0
    lda OBJ_WORK_F,x
    ora OBJ_WORK_G,x
    bne @at1
    CALL RandomWordFG0D5F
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

; @original ActBySubstate0D5F 71:D3BE
; WHAT IT DOES: Runs the routine for the object's substate (Stage 08's overlay).
; HOW: A jump table by the substate. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActBySubstate0D5FJumps 71:D3D0 4 pick=D3D8:PickMoveWhenFacing0D5F,D43E:StartChildByWorkI0D5F,D483:PlayChosenList0D5F,D4BF:RepeatOrStand0D5F
ActBySubstate0D5F:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActBySubstate0D5FJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original ActByState0D5F_54A 71:D54A
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByState0D5F_54AJumps 71:D55C 3 pick=D562:StartWithKind55AndSpeed0D5F,D5BF:CountThenArm0D5F,D5EE:FlyListByWorkD0D5F
ActByState0D5F_54A:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByState0D5F_54AJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original ActThenKeepYOfSlot0D5F 71:D62A
; WHAT IT DOES: Runs ActByState0D5F_630, then KeepYOfWorkFSlot0D5F (Stage 08's overlay).
; HOW: A call and a jump.
; Entry: X the object. Exit: X kept; no caller reads more.
ActThenKeepYOfSlot0D5F:
    .a8
    .i8
    jsr ActByState0D5F_630
    JUMP KeepYOfWorkFSlot0D5F

; @original ActByState0D5F_630 71:D630
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept by each state's routine (StartWithKind55Step0D5F, WaitThenSoundAndHitBox0D5F,
; AnimateHitBoxForCount0D5F); ActThenKeepYOfSlot0D5F reads only X.
; @disc code ActByState0D5F_630Jumps 71:D642 3 pick=D648:StartWithKind55Step0D5F,D67F:WaitThenSoundAndHitBox0D5F,D697:AnimateHitBoxForCount0D5F
ActByState0D5F_630:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByState0D5F_630Jumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original WaitThenSoundAndHitBox0D5F 71:D67F
; WHAT IT DOES: Counts OBJ_WORK_E down; at zero plays sound $26, sets OBJ_WORK_E $40 and OBJ_HITBOX_ON 2 and steps
; the state on (Stage 08's overlay).
; HOW: DEC, SoundCommand, stores, INC.
; Entry: X the object; Y as the caller left it, which SoundCommand keeps. Exit: X kept; ActThenKeepYOfSlot0D5F
; reads only X.
WaitThenSoundAndHitBox0D5F:
    .a8
    .i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$26
    CALL VecSoundCommand
    lda #$40
    sta OBJ_WORK_E,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StartWithFrameFromArg0D5F 71:D75D
; WHAT IT DOES: In state 0, starts the object from its record with its frame from OBJ_START_ARG and sprite set 6
; (Stage 08's overlay).
; HOW: A test, LoadObjectRecord, two stores.
; Entry: X the object. Exit: X kept; no caller reads more.
StartWithFrameFromArg0D5F:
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

; @original ActByState0D60 71:D9F5
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByState0D60Jumps 71:DA07 6 pick=DB84:StartDrifting0D60,DBB3:RideSlotAndCarryPlayer0D60,DC1A:RollAndLandOnFloor0D60,DC70:RollUntilFloorEnds0D60,DCB2:CarryThenState2_0D60,DCBD:CarryAndCountToState3_0D60
ActByState0D60:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByState0D60Jumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original ProbeFloorThreePoints0D60 71:DA13
; WHAT IT DOES: Reads the map 12 pixels left and 12 right of the object, 9 below it, then (FloorUnderCentre0D60) 16
; below its middle, stopping at the first that has tile bits $21 (Stage 08's overlay).
; HOW: 16-bit adds into zTemp00-03 and TerrainTileRead twice, an AND #$21, then the next routine.
; Entry: X the object. Exit: A the tile's bits $21, Z clear when a point has them (returned); zTemp00 the column
; and zTemp02 the row of the last point read; X kept, Y as TerrainTileRead left it.
ProbeFloorThreePoints0D60:
    .a8
    .i8
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    clc
    adc #$FFF4
    sta <zTemp00                ; the point's X: the position plus the offset, one word add
    lda OBJ_Y,y
    clc
    adc #$0009
    sta <zTemp02                ; the point's Y: the position plus 9, one word add
    sep #$20
    .a8
    ply
    CALL StageVec8006_050D
    and #$21
    beq @at0
    rts
@at0:
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    clc
    adc #$000C
    sta <zTemp00                ; the point's X: the position plus the offset, one word add
    lda OBJ_Y,y
    clc
    adc #$0009
    sta <zTemp02                ; the point's Y: the position plus 9, one word add
    sep #$20
    .a8
    ply
    CALL StageVec8006_050D
    and #$21
    beq FloorUnderCentre0D60
    rts

; @original FloorUnderCentre0D60 71:DA5F
; WHAT IT DOES: Reads the map 16 pixels below the object's place (Stage 08's overlay).
; HOW: A 16-bit add into zTemp00-03, TerrainTileRead, AND #$21.
; Entry: X the object. Exit: A the tile's bits $21, Z clear when it has them (returned); zTemp00 the column and
; zTemp02 the row; X kept, Y as TerrainTileRead left it.
FloorUnderCentre0D60:
    .a8
    .i8
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    sta <zTemp00                ; the point's X: the position
    lda OBJ_Y,y
    clc
    adc #$0010
    sta <zTemp02                ; the point's Y: the position plus $10, one word add
    sep #$20
    .a8
    ply
    CALL StageVec8006_050D
    and #$21
    rts

; @original MoveXAndBounceOffWalls0D60 71:DA9E
; WHAT IT DOES: Moves the object along X; with OBJ_START_ARG not negative, reads the map ahead of it on the side it
; moves to, $0E below, and at a wall (bit 1) moves it back out of the tile and turns its X speed round (Stage 08's
; overlay).
; HOW: ApplyVelocityX, a word table read by the speed's sign, TerrainTileRead, a subtract of the column or an add
; from a table by it, NegateVelocityX.
; Entry: X the object. Exit: X kept; its callers read only X.
; @disc bytes MoveXAndBounceOffWalls0D60Pushes 71:DB02 8
; @disc bytes MoveXAndBounceOffWalls0D60Offsets 71:DB0A 4
MoveXAndBounceOffWalls0D60:
    .a8
    .i8
    CALL VecApplyVelocityX
    lda OBJ_START_ARG,x
    bmi @at0
    phy
    txa
    asl a
    tay
    lda OBJ_VX+1,y
    ply
    asl a
    rol a
    and #$01
    asl a
    tay
    rep #$20
    .a16
    lda MoveXAndBounceOffWalls0D60Offsets,y
    sta <zTemp08                ; the side's offset, one word
    sep #$20
    .a8
    dec <zTemp08                ; its low byte less one, alone (the original's DEC, no borrow)
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    clc
    adc <zTemp08
    sta <zTemp00                ; the point's X: the position plus the offset, one word add
    lda OBJ_Y,y
    clc
    adc #$000E
    sta <zTemp02                ; the point's Y: the position plus $0E, one word add
    sep #$20
    .a8
    ply
    CALL StageVec8006_050D
    and #$02
    beq @at0
    phy
    SLOT_Y2
    lda OBJ_VX+1,y
    YKEEP
    bmi @at1
    phy
    txa
    asl a
    tay
    lda OBJ_X,y
    sec
    sbc <zTemp00
    sta OBJ_X,y
    YKEEP
    CALL VecNegateVelocityX
@at0:
    rts
@at1:
    ldy <zTemp00
    phy
    txa
    asl a
    tay
    lda OBJ_X,y
    YKEEP
    clc
    adc MoveXAndBounceOffWalls0D60Pushes,y
    phy
    SLOT_Y2
    sta OBJ_X,y
    YKEEP
    CALL VecNegateVelocityX
    rts

; @original RideSlotAndCarryPlayer0D60 71:DBB3
; WHAT IT DOES: Puts the object 8 pixels below the slot in OBJ_WORK_H, sets its speed to the move that made
; (keeping the old place in OBJ_WORK_I to L), and carries the player by it (CarryPlayerByHeightTable0D60) (Stage
; 08's overlay).
; HOW: Copies, the speeds from the 16-bit differences, then a call. 16-bit: his X is one word copy from the carrying slot (OBJ_WORK_H) and his Y one word add of 8 (the slots doubled in X and Y); the speeds are byte chains between the fraction arrays and the position's low byte (separate arrays). The old place's fractions and low bytes are kept in OBJ_WORK_I to L.
; Entry: X the object. Exit: X kept; no caller reads more.
RideSlotAndCarryPlayer0D60:
    .a8
    .i8
    lda OBJ_X_FRAC,x
    sta OBJ_WORK_I,x
    lda OBJ_Y_FRAC,x
    sta OBJ_WORK_K,x
    txa
    asl a
    tay                         ; Y the slot doubled
    lda OBJ_X,y
    sta OBJ_WORK_J,x            ; the old place's low bytes, alone (byte data)
    lda OBJ_Y,y
    sta OBJ_WORK_L,x
    phy
    ldy OBJ_WORK_H,x
    lda OBJ_Y_FRAC,y
    sta OBJ_Y_FRAC,x
    tya
    asl a
    tay                         ; Y the carrying slot doubled
    pla
    phx
    tax                         ; X the slot doubled
    rep #$20
    .a16
    lda OBJ_X,y
    sta OBJ_X,x                 ; his X is the carrying slot's: one word copy
    lda OBJ_Y,y
    clc
    adc #$0008
    sta OBJ_Y,x                 ; his Y is its Y plus 8: one word add
    sep #$20
    .a8
    txy                         ; Y the slot doubled again
    plx
    lda OBJ_X_FRAC,x
    sec
    sbc OBJ_WORK_I,x
    sta OBJ_VX,y
    lda OBJ_X,y
    sbc OBJ_WORK_J,x
    sta OBJ_VX+1,y
    lda OBJ_Y_FRAC,x
    sec
    sbc OBJ_WORK_K,x
    sta OBJ_VY,y
    lda OBJ_Y,y
    sbc OBJ_WORK_L,x
    sta OBJ_VY+1,y
    CALL CarryPlayerByHeightTable0D60
    rts

; @original RollAndLandOnFloor0D60 71:DC1A
; WHAT IT DOES: Carries the player, moves along X bouncing off walls and moves along Y; finding no floor (or with
; OBJ_START_ARG negative) falls faster; on floor, when falling at 2 or more and on the first screen goes to state 4
; with OBJ_WORK_G $10 and sound $2C, turns its X speed round on tile bit 5, sits on the floor with no Y speed and
; steps the state on; then rolls its frames (Stage 08's overlay).
; HOW: Calls, ApplyVelocityY, ProbeFloorThreePoints0D60, FallFasterTo4_0D60, compares, SoundCommand,
; NegateVelocityX, RiseByTemp02_0D60, stores, then the frame piece. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more. The PHA and PLA keep the tile's bits across the landing
; test: the C keeps them in a local.
RollAndLandOnFloor0D60:
    .a8
    .i8
    CALL CarryPlayerByHeightTable0D60
    jsr MoveXAndBounceOffWalls0D60
    CALL VecApplyVelocityY
    lda OBJ_START_ARG,x
    bmi @at0
    jsr ProbeFloorThreePoints0D60
    bne @at1
@at0:
    CALL FallFasterTo4_0D60
    jmp RollFrames0D60
@at1:
    pha
    phy
    txa
    asl a
    tay
    lda OBJ_VY+1,y
    ply
    cmp #$02
    bcc @at2
    phy
    SLOT_Y2
    lda OBJ_X+1,y
    ora OBJ_Y+1,y
    YKEEP
    bne @at2
    lda #$04
    sta OBJ_STATE,x
    lda #$10
    sta OBJ_WORK_G,x
    lda #$2C
    CALL VecSoundCommand
@at2:
    pla
    and #$20
    beq @at3
    phy
    txa
    asl a
    tay
    lda OBJ_VY+1,y
    ply
    cmp #$02
    bcc @at3
    CALL VecNegateVelocityX
@at3:
    CALL RiseByTemp02_0D60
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
    inc OBJ_STATE,x
    jmp RollFrames0D60

; @original RollUntilFloorEnds0D60 71:DC70
; WHAT IT DOES: Carries the player and moves along X bouncing off walls; with OBJ_START_ARG not negative, sits on
; the floor under its middle until there is none, and with it negative goes on until its X is $A2 (clearing it at X
; low byte $F0 with the high byte not 0); then clears OBJ_WORK_D and E, keeps its X speed in OBJ_WORK_F and steps
; the state on; it rolls its frames throughout (Stage 08's overlay).
; HOW: Calls, FloorUnderCentre0D60, RiseByTemp02_0D60, compares of the X bytes, ClearObject, stores, the frame
; piece.
; Entry: X the object. Exit: X kept; no caller reads more.
RollUntilFloorEnds0D60:
    .a8
    .i8
    CALL CarryPlayerByHeightTable0D60
    jsr MoveXAndBounceOffWalls0D60
    lda OBJ_START_ARG,x
    bmi @at0
    jsr FloorUnderCentre0D60
    beq @at1
    CALL RiseByTemp02_0D60
@at2:
    jmp RollFrames0D60
@at3:
    phy
    txa
    asl a
    tay
    lda OBJ_X,y
    ply
    cmp #$F0
    bne @at2
    JUMP VecClearObject
@at0:
    phy
    SLOT_Y2
    lda OBJ_X+1,y
    YKEEP
@at4:
    bne @at3
    phy
    txa
    asl a
    tay
    lda OBJ_X,y
    ply
    cmp #$A2
    bne @at2
@at1:
    lda #$00
    sta OBJ_WORK_D,x
    lda #$00
    sta OBJ_WORK_E,x
    phy
    SLOT_Y2
    lda OBJ_VX+1,y
    YKEEP
    sta OBJ_WORK_F,x
    inc OBJ_STATE,x
    jmp RollFrames0D60

; @original CarryThenState2_0D60 71:DCB2
; WHAT IT DOES: Carries the player, puts the object in state 2 and rolls its frames (Stage 08's overlay).
; HOW: A call, a store, the frame piece.
; Entry: X the object. Exit: X kept; no caller reads more.
CarryThenState2_0D60:
    .a8
    .i8
    CALL CarryPlayerByHeightTable0D60
    lda #$02
    sta OBJ_STATE,x
    jmp RollFrames0D60

; @original CarryAndCountToState3_0D60 71:DCBD
; WHAT IT DOES: Carries the player and counts OBJ_WORK_G down; at zero puts the object in state 3 (Stage 08's
; overlay).
; HOW: A call, DEC, a store.
; Entry: X the object. Exit: X kept; no caller reads more.
CarryAndCountToState3_0D60:
    .a8
    .i8
    CALL CarryPlayerByHeightTable0D60
    dec OBJ_WORK_G,x
    bne @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original RollFrames0D60 71:DCCB
; WHAT IT DOES: Every $10 frames steps the object's frame through $3B to $42, up while it moves left and down
; otherwise, wrapping round (Stage 08's overlay).
; HOW: INC and a compare of OBJ_ANIM_TIMER, INC or DEC of the frame, compares, then ReturnOnly0D60.
; Entry: X the object. Exit: X kept; no caller reads more.
RollFrames0D60:
    .a8
    .i8
    lda #$10
    inc OBJ_ANIM_TIMER,x
    cmp OBJ_ANIM_TIMER,x
    beq @s4
    rts
@s4:
    stz OBJ_ANIM_TIMER,x
    phy
    SLOT_Y2
    lda OBJ_VX+1,y
    YKEEP
    bpl @at0
    inc OBJ_FRAME,x
    lda OBJ_FRAME,x
    cmp #$43
    beq @s5
    rts
@s5:
    lda #$3B
    bra @at1
@at0:
    dec OBJ_FRAME,x
    lda OBJ_FRAME,x
    cmp #$3A
    beq @s6
    rts
@s6:
    lda #$42
@at1:
    sta OBJ_FRAME,x
    JUMP ReturnOnly0D60    ; the original falls into it

; @original ActByKind59To5C0D6C 74:DA00
; WHAT IT DOES: Runs the object by its kind: $59 by the routine for its state, $5A nothing, $5B by
; ActByStateKind5B0D6C, $5C by FlyAndFallKind5C0D6C; other kinds nothing (Stage 08's overlay).
; HOW: Kind compares, then a jump table by the state or a piece. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; RunKindsInBankC0D5A reads no register after it.
; @disc code ActByKind59To5C0D6CJumps 74:DA2F 4 pick=DA37:DrawList6AndSetScroll0D6C,DA56:StartWhenWorkH0D6C,DA69:CountDownAndDrawLists0D6C,DABD:CountUpThenRestoreScroll0D6C
ActByKind59To5C0D6C:
    .a8
    .i8
    lda OBJ_KIND,x
    cmp #$59
    beq @at0
    cmp #$5A
    bne @at1
    jmp ReturnForKind5A0D6C
@at1:
    cmp #$5B
    bne @at2
    jmp ActByStateKind5B0D6C
@at2:
    cmp #$5C
    bne @at3
    jmp FlyAndFallKind5C0D6C
@at3:
    rts
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByKind59To5C0D6CJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original DrawList6AndSetScroll0D6C 74:DA37
; WHAT IT DOES: Draws block list 6 (DrawBlockListToVram0D6C), puts the object at Y $C0, sets StageVramBuffer+$13 to
; $31 and the scroll's X limit to $0280, and steps the state on (Stage 08's overlay).
; HOW: A call with X kept on the stack, stores, INC.
; Entry: X the object. Exit: X kept; no caller reads more. The PHX and PLX only keep the object across
; DrawBlockListToVram0D6C: the C keeps it in slot.
DrawList6AndSetScroll0D6C:
    .a8
    .i8
    phx
    lda #$06
    jsr DrawBlockListToVram0D6C
    plx
    lda #$C0
    phy
    SLOT_Y2
    sta OBJ_Y,y
    ply
    lda #$31
    sta StageVramBuffer+19
    lda #$02
    sta ScrollXMaxHi
    lda #$80
    sta ScrollXMaxLo
    inc OBJ_STATE,x
    rts

; @original CountDownAndDrawLists0D6C 74:DA69
; WHAT IT DOES: Sets StageVramBuffer+$13 to $23, the player's OBJ_WORK_E $80 and OBJ_WORK_F $10 and turns the
; player's hit box off; runs LevelWordByStep0D6C, spawns kind $9E (SpawnKind9EScattered0D6C) once OBJ_WORK_F is
; below $A0, and counts OBJ_WORK_F down; below $60 also counts OBJ_WORK_E down and each time it ends draws block
; list OBJ_WORK_D, steps that on, and after list 5 sets OBJ_WORK_F $80 and steps the state on, else OBJ_WORK_E $0C
; (Stage 08's overlay).
; HOW: Stores, two calls, compares, DECs, DrawBlockListToVram0D6C, INC and compares.
; Entry: X the object. Exit: X kept; no caller reads more. The PHX and PLX only keep the object across
; DrawBlockListToVram0D6C: the C keeps it in slot.
CountDownAndDrawLists0D6C:
    .a8
    .i8
    lda #$23
    sta StageVramBuffer+19
    lda #$80
    sta OBJ_WORK_E
    lda #$10
    sta OBJ_WORK_F
    stz OBJ_HITBOX_ON
    CALL LevelWordByStep0D6C
    lda OBJ_WORK_F,x
    cmp #$A0
    bcs @at0
    CALL SpawnKind9EScattered0D6C
    lda OBJ_WORK_F,x
    cmp #$60
    bcc @at1
@at0:
    dec OBJ_WORK_F,x
    rts
@at1:
    dec OBJ_WORK_F,x
    dec OBJ_WORK_E,x
    bne @at2
    lda OBJ_WORK_D,x
    phx
    jsr DrawBlockListToVram0D6C
    plx
    lda OBJ_WORK_D,x
    inc a
    sta OBJ_WORK_D,x
    cmp #$06
    beq @at3
    lda #$0C
    sta OBJ_WORK_E,x
@at2:
    rts
@at3:
    lda #$80
    sta OBJ_WORK_F,x
    inc OBJ_STATE,x
    rts

; @original CountUpThenRestoreScroll0D6C 74:DABD
; WHAT IT DOES: Runs SpawnKind9EEvery8_0D6C and LevelWordByStep0D6C and steps OBJ_WORK_F on; when it wraps to 0,
; clears the level word at $3EB8, records the object's event, sets StageVramBuffer+$13 to $23, the scroll's X limit
; to $0700 and the player's OBJ_HITBOX_ON 1, and clears the object (Stage 08's overlay).
; HOW: Two calls, INC, stores, RecordObjectEvent, ClearObject.
; Entry: X the object. Exit: X kept; no caller reads more.
CountUpThenRestoreScroll0D6C:
    .a8
    .i8
    CALL SpawnKind9EEvery8_0D6C
    CALL LevelWordByStep0D6C
    inc OBJ_WORK_F,x
    beq @at0
    rts
@at0:
    stz RasterWaterWanted
    stz LevelYHi
    CALL VecRecordObjectEvent
    lda #$23
    sta StageVramBuffer+19
    lda #$07
    sta ScrollXMaxHi
    lda #$00
    sta ScrollXMaxLo
    lda #$01
    sta OBJ_HITBOX_ON
    JUMP VecClearObject

; @original DrawBlockListToVram0D6C 74:DBC6
; WHAT IT DOES: Draws the block list whose index is in A: from each VRAM address in it, copies each block it names
; to VRAM (CopyBlockToVram0D6C), 4 on per block, until $FE gives a new address or $FF ends it (Stage 08's overlay).
; HOW: A word table read by twice A, a loop of reads through zTemp00 with calls, and adds of 4.
; Entry: A the list's index. Exit: no caller reads a register (they keep X with PHX and PLX).
; @disc ptrs DrawBlockListToVram0D6CLists 74:DC5D 7
DrawBlockListToVram0D6C:
    .a8
    .i8
    asl a
    tay
    rep #$20
    .a16
    lda DrawBlockListToVram0D6CLists,y
    sta <zTemp00
    sep #$20
    .a8
    CLY_KEEP
@at1:
    lda (<zTemp00),y
    sta <zTemp10
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp11
    sta <zTemp09
    iny
@at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    beq @at0
    cmp #$FE
    beq @at1
    phy
    CALL CopyBlockToVram0D6C
    ply
    lda <zTemp08
    clc
    adc #$04
    sta <zTemp08
    sta <zTemp10
    lda <zTemp09
    sta <zTemp11
    bra @at2
@at0:
    rts

; @original ReturnForKind5A0D6C 74:DD19
; WHAT IT DOES: Returns; what ActByKind59To5C0D6C runs for kind $5A (Stage 08's overlay).
; HOW: RTS.
; Entry: nothing in the registers. Exit: all kept.
ReturnForKind5A0D6C:
    .a8
    .i8
    rts

; @original ActByStateKind5B0D6C 74:DD2A
; WHAT IT DOES: Runs the routine for the object's state (Stage 08's overlay).
; HOW: A jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc code ActByStateKind5B0D6CJumps 74:DD3C 5 pick=DD46:SetUpSmallPiece0D6C,DD68:FallToB0ThenArm0D6C,DD83:Kind9BAtFifthHit0D6C,DDB2:StartKind5CRowsThenMask0D6C,DDEE:SpawnKind9EEvery8Counts0D6C
ActByStateKind5B0D6C:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ActByStateKind5B0D6CJumps,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original StartKind5CRowsThenMask0D6C 74:DDB2
; WHAT IT DOES: While slot $1E does not hold kind $9B, counts OBJ_WORK_M down; at zero starts three objects of kind
; $5C (StartKind5CByWorkL0D6C), and with all three started masks tiles by the record (MaskTilesByRecord0D6C), sets
; OBJ_WORK_M 4 and steps OBJ_WORK_L on, and at $12 sets OBJ_WORK_M $81 and steps the state on (Stage 08's overlay).
; HOW: A kind compare, DEC, three calls each needing C set, a call with X kept on the stack, stores, INC and a
; compare.
; Entry: X the object. Exit: X kept; no caller reads more. The PHX and PLX only keep the object across
; MaskTilesByRecord0D6C: the C keeps it in slot.
StartKind5CRowsThenMask0D6C:
    .a8
    .i8
    lda OBJ_KIND+30
    cmp #$9B
    beq @at0
    lda OBJ_WORK_M,x
    beq @at1
    dec OBJ_WORK_M,x
    rts
@at1:
    CALL StartKind5CByWorkL0D6C
    bcc @at0
    CALL StartKind5CByWorkL0D6C
    bcc @at0
    CALL StartKind5CByWorkL0D6C
    bcc @at0
    phx
    CALL MaskTilesByRecord0D6C
    plx
    lda #$04
    sta OBJ_WORK_M,x
    inc OBJ_WORK_L,x
    lda OBJ_WORK_L,x
    cmp #$12
    bcc @at0
    lda #$81
    sta OBJ_WORK_M,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SpawnKind9EEvery8Counts0D6C 74:DDEE
; WHAT IT DOES: Counts OBJ_WORK_M down, clearing the object at zero; every 8 counts starts an object of kind $9E in
; a free slot from $20 (StartKind9EInY0D6C), plays sound $C1 and sets OBJ_WORK_H of slot $19 to 1 (Stage 08's
; overlay).
; HOW: DEC, ClearObject, TST #$07, FindFreeSlotFrom20, a call, SoundCommand, a store.
; Entry: X the object. Exit: X kept; no caller reads more.
SpawnKind9EEvery8Counts0D6C:
    .a8
    .i8
    dec OBJ_WORK_M,x
    bne @at0
    JUMP VecClearObject
@at0:
    TST_KEEP $07, {OBJ_WORK_M,x}
    bne @at1
    CALL VecFindFreeSlotFrom20
    bcc @at1
    CALL StartKind9EInY0D6C
    lda #$C1
    CALL VecSoundCommand
    lda #$01
    sta OBJ_WORK_H+25
@at1:
    rts

; @original FlyAndFallKind5C0D6C 74:DE7D
; WHAT IT DOES: In state 0 gives the object sprite set 3, frame $6A, attribute $10, OBJ_WORK_D 6 and the X and Y
; speeds two tables give by its slot's low two bits, and steps the state on; later counts OBJ_WORK_D down, clearing
; it at zero, moves by its speed and adds $10 to its Y speed (Stage 08's overlay).
; HOW: Stores and word table reads by twice the slot's low bits; or DEC, ClearObject, ApplyVelocityX and
; ApplyVelocityY, a 16-bit add.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc bytes FlyAndFallKind5C0D6CSpeedsX 74:DED6 8
; @disc bytes FlyAndFallKind5C0D6CSpeedsY 74:DEDE 8
FlyAndFallKind5C0D6C:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$6A
    sta OBJ_FRAME,x
    txa
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda FlyAndFallKind5C0D6CSpeedsX,y
    sta OBJ_VX,x
    lda FlyAndFallKind5C0D6CSpeedsY,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    lda #$06
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    rts
@at0:
    dec OBJ_WORK_D,x
    bne @at1
    JUMP VecClearObject
@at1:
    CALL VecApplyVelocityX
    CALL VecApplyVelocityY
    SLOT2
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0010
    sta OBJ_VY,y                ; the Y speed plus $10: one word add
    sep #$20
    .a8
    YKEEP
    rts

; AnimList_71_C60F: an animation list the routines point at
; @disc bytes AnimList_71_C60F 71:C60F 13
; AnimList_71_C653: an animation list the routines point at
; @disc bytes AnimList_71_C653 71:C653 11
; AnimList_71_C671: an animation list the routines point at
; @disc bytes AnimList_71_C671 71:C671 15
; BlockList_74_DC6B: a block list the routines point at
; @disc bytes BlockList_74_DC6B 74:DC6B 36
; BlockList_74_DC8F: a block list the routines point at
; @disc bytes BlockList_74_DC8F 74:DC8F 30
; BlockList_74_DCAD: a block list the routines point at
; @disc bytes BlockList_74_DCAD 74:DCAD 24
; BlockList_74_DCC5: a block list the routines point at
; @disc bytes BlockList_74_DCC5 74:DCC5 18
; BlockList_74_DCD7: a block list the routines point at
; @disc bytes BlockList_74_DCD7 74:DCD7 12
; BlockList_74_DCE3: a block list the routines point at
; @disc bytes BlockList_74_DCE3 74:DCE3 12
; BlockList_74_DCEF: a block list the routines point at
; @disc bytes BlockList_74_DCEF 74:DCEF 42

; ---- jump-table targets the disassembly has no routine for (item 7 of snes/game/INTEGRATION.txt) ----
; @original NoRoutine08_C39D 81:C39D
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine08_C39D:
    .a8
    .i8
    lda OBJ_STATE
    cmp #$02
    beq @LC3A6
    clc
    rts
@LC3A6:
    sec
    rts

; @original NoRoutine08_C8C0 71:C8C0
; WHAT IT DOES: code of the disc a jump table of this file enters, which the disassembly has no routine for (converted from the disc bytes).
; HOW: The instructions as they are, from the entry on.
; Entry: X the object. Exit: as the code leaves them.
NoRoutine08_C8C0:
    .a8
    .i8
    lda OBJ_SPRITE_ATTR+1,x
    sta OBJ_SPRITE_ATTR,x
    lda OBJ_HEALTH+1,x
    cmp #$08
    bcs @LC8E3
    lda OBJ_PACE+1,x
    and #$FC
    sta OBJ_PACE+1,x
    lda OBJ_LOOP_FLAGS,x
    and #$FD
    sta OBJ_LOOP_FLAGS,x
    stz OBJ_SPRITE_ATTR,x
    inc OBJ_STATE,x
@LC8E3:
    rts

