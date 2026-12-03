; Stage 0E's overlay objects: asm/rondo/object/stage0e_objects_c.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; Tables and frame lists are read from the disc (the @disc lines; a frame list's address goes to the callee in zTemp10-11 as this file's
; own address). The one place that writes the video memory (the tile rows of HitCountdownThenTileRows161E) is split off as
; HitCountdownThenTileRowsDraw161E, a CALL (hw/stage0e_objects_c.txt). The words of the doubled slot arrays are reached as 16-bit words; the macros below remain only for the
; single bytes of a word that the original uses on their own.
.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export ResetScrollAndSetUpSection160E, HeadForRandomPoint161B, State6WhenBit7_161B, StartWorkD50_161B, LandThenNextState161B, DriftTowardUntilNear161B
.export CheckGroundAhead161C, DriftAwayUntilFar161C, LandThenNextSubstate161C, StepTowardUntilNear161C, CountDownToState6_161C, StepAwayUntilFar161C
.export AlternateSubstate1Or2_161C, FindObjectNear161C, WaitLevelWithPlayer161D, StartKind4BAtListEnd161D, CountDownThenState3_161D, HeadForPointByArg161D
.export ClearHoldSetRise161D, MoveWhileAbovePlayer161D, HeadForPointThenState2_161D, RiseFacingByArg161D, LaunchPlayerAtStep3_161D, HoldPlayerOnLightHit161D
.export SubstateByCount161D, SpeedByFacing161D, StartDelayedFallByArg161E, FallSpawningKind9B161E, CountDownSpawning161E, StartKindA2AtCountHeight161E
.export Frame5NextState161E, SinkSpawningKindA2_161E, WaitPlayerNearThenCount161E, SinkAsSlopedBlock161E, HitCountdownThenTileRows161E, StartOnly161F
.export CopySlotsFlipped161F, RestoreXReturn161F, ClearSlotsToEnd161F, BlankFramesToEnd161F, ScrollInWindow161F, AnimateCopyOfPlayer161F
.export CopySlotSpriteFlipped161F, CopyPlaceFlipped161F, BlankFrameClearCarry161F, IsCopiedSlot161F, Frame39_161F, SwingAngleBySine161F
.export FrameByAngle161F, FollowChainLink161F, SetField8CFromArg161F, StartFrameByArg161F

; @disc load stage 14
; @disc bytes ResetScrollAndSetUpSection160EByEffect 6B:88CE 30
; @disc bytes HeadForRandomPoint161BPoints 70:B49E 32
; @disc bytes HeadForRandomPoint161BList 70:B52A 9
; @disc bytes WaitLevelWithPlayer161DList 71:C0B2 11
; @disc bytes StartKind4BAtListEnd161DList 71:C0DB 13
; @disc bytes HeadForPointByArg161DPoints 71:C1C8 8
; @disc bytes HeadForPointByArg161DList 71:C1D0 11
; @disc bytes RiseFacingByArg161DList 71:C238 11
; @disc bytes RiseFacingByArg161DFacings 71:C308 2
; @disc bytes LaunchPlayerAtStep3_161DList 71:C351 17
; @disc bytes LaunchPlayerAtStep3_161DSpeeds 71:C362 4
; @disc bytes HoldPlayerOnLightHit161DTargets 71:C59A 2
; @disc bytes HoldPlayerOnLightHit161DSteps 71:C5A2 2
; @disc bytes SubstateByCount161DSubstates 71:C717 8
; @disc bytes SpeedByFacing161DSpeeds 71:C7A2 4
; @disc bytes StartDelayedFallByArg161EWaits 71:C943 6
; @disc bytes FallSpawningKind9B161EOffsets 71:C9A0 12
; @disc bytes CountDownSpawning161EHeights 71:CBD4 5
; @disc bytes AnimateCopyOfPlayer161FSteps 71:D33E 14
; @disc bytes FollowChainLink161FHeights 71:D5B0 16

.segment "CODE"
.a8
.i8

; Words of the doubled slot arrays, a byte at a time, by the slot in X (or Y): the register doubled on the stack.
.macro LDWX array, off       ; A the byte of the slot X's word; Y kept; N, Z from it; C and V kept
    php
    phy
    txa
    asl a
    tay
    lda array+off,y
    ply
    plp
    ora #$00
.endmacro

.macro LDWY array, off       ; A the byte of the slot Y's word; X kept; N, Z from it; C and V kept
    php
    phx
    tya
    asl a
    tax
    lda array+off,x
    plx
    plp
    ora #$00
.endmacro

.macro OPWX op, array, off     ; op (adc sbc cmp ora and eor inc dec) with the byte of the slot X's word; A, C in; X and Y kept
    phx
    pha
    php
    txa
    asl a
    tax
    plp
    pla
    op array+off,x
    XKEEP
.endmacro

.macro OPWY op, array, off     ; as OPWX with the slot in Y
    phy
    pha
    php
    tya
    asl a
    tay
    plp
    pla
    op array+off,y
    YKEEP
.endmacro

.macro STWX array, off       ; the byte of the slot X's word := A; A, Y and every flag kept
    php
    phy
    pha
    txa
    asl a
    tay
    pla
    sta array+off,y
    ply
    plp
.endmacro

.macro STWY array, off       ; the byte of the slot Y's word := A; A, X and every flag kept
    php
    phx
    pha
    tya
    asl a
    tax
    pla
    sta array+off,x
    plx
    plp
.endmacro


; @original ResetScrollAndSetUpSection160E 6B:88FB
; WHAT IT DOES: Keeps ScrollXHiScreen and ScrollXLo in zBiosAl-Ah, clears the scroll bytes from ScrollXFrac and the
; column blocks and the player's sprite flip, loads the section's entry (LoadStageEntryU, zField8E kept), maps
; overlay bank 7 and runs StageSetUpScroll; when the table says the raster effect needs it, clears again, loads the
; entry again and runs StageSetUpScrollByEffect; then clears once more and runs into LoadStageEntryU (Stage 0E's
; overlay).
; HOW: TAI fills from KernelZeros ($30 and $88 bytes), PHA/PLA of zField8E around the loads, a table read by
; zRasterEffect.
; Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
ResetScrollAndSetUpSection160E:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    jsr ResetScrollAndSetUpSection160E_zero
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    CALL LoadStageEntryU
    pla
    sta <zField8E
    CALL MapOverlayBank7
    CALL StageSetUpScroll
    ldy <zRasterEffect
    lda ResetScrollAndSetUpSection160EByEffect,y
    beq ResetScrollAndSetUpSection160E_at0
    jsr ResetScrollAndSetUpSection160E_zero
    lda <zField8E
    pha
    CALL LoadStageEntryU
    pla
    sta <zField8E
    CALL StageSetUpScrollByEffect
ResetScrollAndSetUpSection160E_at0:
    jsr ResetScrollAndSetUpSection160E_zero
    JUMP LoadStageEntryU                    ; the original runs on into it

; The original's block fills (TAI from KernelZeros, zeros): $30 bytes from ScrollXFrac and $88 from ScrollColumnBlocks;
; A, X, Y and the flags kept as the block moves keep them.
ResetScrollAndSetUpSection160E_zero:
    php
    phx
    ldx #$2F
ResetScrollAndSetUpSection160E_zero1:
    stz ScrollXFrac,x
    dex
    bpl ResetScrollAndSetUpSection160E_zero1
    CLEAR_ORIG_3E66_136
    plx
    plp
    rts

; @original HeadForRandomPoint161B 70:B3B7
; WHAT IT DOES: Counts OBJ_WORK_K down; at zero reloads it with $60 to $9F at random, sets OBJ_WORK_D $30 and steps
; the state on (substate 0). Otherwise animates, every 32 counts of OBJ_WORK_E turns by its side of the player,
; every $30 to $6F frames picks one of eight points at random (OBJ_WORK_I), moves at angle OBJ_WORK_F with speed
; OBJ_WORK_G-H, turns that angle two steps toward the point, and speeds up by $10/256 to $1C0 while within 4 of the
; point's angle, else slows by $10/256 to $80 (Stage 0E's overlay).
; HOW: DEC and NextRandom; StepObjectFrames with the list at $B52A, SideOfPlayer, SetVelocityFromAngle and
; ApplyVelocity, a four-byte table read by OBJ_WORK_I, AngleToPoint, TurnAngleToward (even angles), 16-bit adds and
; subtracts.
; 16-bit: the list pointer and the point's two words are one 16-bit load/store each; the speed G-H, a pair of separate byte arrays (OBJ_WORK_G, OBJ_WORK_H), stays byte adds.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
HeadForRandomPoint161B:
.a8
.i8
    dec OBJ_WORK_K,x
    bne HeadForRandomPoint161B_at0
    CALL VecNextRandom
    and #$3F
    clc
    adc #$60
    sta OBJ_WORK_K,x
    lda #$30
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
HeadForRandomPoint161B_at0:
    lda OBJ_WORK_E,x
    and #$1F
    bne HeadForRandomPoint161B_at1
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
HeadForRandomPoint161B_at1:
    rep #$20
    .a16
    lda #.loword(HeadForRandomPoint161BList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_J,x
    bne HeadForRandomPoint161B_at2
    CALL VecNextRandom
    and #$3F
    clc
    adc #$30
    sta OBJ_WORK_J,x
    CALL VecNextRandom
    and #$07
    sta OBJ_WORK_I,x
HeadForRandomPoint161B_at2:
    dec OBJ_WORK_J,x
    lda OBJ_WORK_H,x
    sta <zTemp00
    lda OBJ_WORK_G,x
    sta <zTemp01
    lda OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_I,x
    asl a
    asl a
    tay
    rep #$20
    .a16
    lda HeadForRandomPoint161BPoints,y
    sta <zTemp08
    lda HeadForRandomPoint161BPoints+2,y
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    sta <zTemp02
    lda #$02
    sta <zTemp00
    lda OBJ_WORK_F,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FE
    sta OBJ_WORK_F,x
    sec
    sbc <zTemp02
    clc
    adc #$04
    cmp #$08
    bcs HeadForRandomPoint161B_at3
    lda OBJ_WORK_G,x
    cmp #$01
    bcc HeadForRandomPoint161B_at4
    lda OBJ_WORK_H,x
    cmp #$C0
    bcc HeadForRandomPoint161B_at4
    lda #$01
    sta OBJ_WORK_G,x
    lda #$C0
    sta OBJ_WORK_H,x
    rts
HeadForRandomPoint161B_at4:
    lda OBJ_WORK_H,x
    clc
    adc #$10
    sta OBJ_WORK_H,x
    lda OBJ_WORK_G,x
    adc #$00
    sta OBJ_WORK_G,x
HeadForRandomPoint161B_at6:
    rts
HeadForRandomPoint161B_at3:
    lda OBJ_WORK_G,x
    bne HeadForRandomPoint161B_at5
    lda OBJ_WORK_H,x
    cmp #$80
    bcc HeadForRandomPoint161B_at6
HeadForRandomPoint161B_at5:
    lda OBJ_WORK_H,x
    sec
    sbc #$10
    sta OBJ_WORK_H,x
    lda OBJ_WORK_G,x
    sbc #$00
    sta OBJ_WORK_G,x
    rts

; @original State6WhenBit7_161B 70:B7C6
; WHAT IT DOES: With bit 7 of the object's hit flags set, goes to state 6 (Stage 0E's overlay).
; HOW: LDA, AND, STA.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
State6WhenBit7_161B:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq State6WhenBit7_161B_at0
    lda #$06
    sta OBJ_STATE,x
State6WhenBit7_161B_at0:
    rts

; @original StartWorkD50_161B 70:B7D3
; WHAT IT DOES: Starts the object with OBJ_WORK_D $50 and OBJ_WORK_E and OBJ_WORK_F 0 (Stage 0E's overlay).
; HOW: LoadObjectRecord and stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartWorkD50_161B:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$50
    sta OBJ_WORK_D,x
    stz OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    rts

; @original LandThenNextState161B 70:B7E2
; WHAT IT DOES: Falls and lands with probe height 4, stepping the state on when it lands (Stage 0E's overlay).
; HOW: StopOnLanding's carry, INC.
; Entry: X the object; Y and C as the caller left them (the routines called take them). Exit: X kept; no caller reads
; more (it ends an object's handler).
LandThenNextState161B:
.a8
.i8
    lda #$04
    CALL VecStopOnLanding
    bcc LandThenNextState161B_at0
    inc OBJ_STATE,x
LandThenNextState161B_at0:
    rts

; @original DriftTowardUntilNear161B 70:B7ED
; WHAT IT DOES: Moves (AnimateThenDrift161C) with OBJ_WORK_E the side of the player, goes to state 3 once the
; player is less than $4C away, then checks the ground ahead (CheckGroundAhead161C) (Stage 0E's overlay).
; HOW: A call, SideOfPlayer, DistanceXToPlayer and a compare, then the piece.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DriftTowardUntilNear161B:
.a8
.i8
    CALL AnimateThenDrift161C
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$4C
    bcs DriftTowardUntilNear161B_at0
    lda #$03
    sta OBJ_STATE,x
DriftTowardUntilNear161B_at0:
    jmp CheckGroundAhead161C

; @original CheckGroundAhead161C 70:B897
; WHAT IT DOES: Probes the floor; unless all three columns have floor, or when a wall probe finds a wall, restarts
; the animation in state 5, substate 0; otherwise counts OBJ_WORK_D down and at zero restarts the animation in
; state 4 (Stage 0E's overlay).
; HOW: ProbeTerrain request 9, an AND of the three TileHit bytes, ProbeTerrain request $22, stores or DEC.
; Entry: X the object; Y and C as the caller left them (the routines called take them). Exit: X kept; no caller reads
; more (it ends an object's handler).
CheckGroundAhead161C:
.a8
.i8
    lda #$04
    sta <SpriteFlipMask
    lda #$09
    CALL VecProbeTerrain
    lda TileHit
    and TileHit+1
    and TileHit+2
    and #$01
    beq CheckGroundAhead161C_at0
    lda #$04
    sta <SpriteFlipMask
    lda #$22
    CALL VecProbeTerrain
    and #$02
    beq CheckGroundAhead161C_at1
CheckGroundAhead161C_at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    lda #$05
    sta OBJ_STATE,x
    rts
CheckGroundAhead161C_at1:
    dec OBJ_WORK_D,x
    bne CheckGroundAhead161C_at2
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
CheckGroundAhead161C_at2:
    rts

; @original DriftAwayUntilFar161C 70:B8DA
; WHAT IT DOES: Moves (AnimateThenDrift161C) with OBJ_WORK_E away from the player, goes to state 2 once the player
; is $6C or more away, then checks the ground ahead (CheckGroundAhead161C) (Stage 0E's overlay).
; HOW: A call, SideOfPlayer flipped, DistanceXToPlayer and a compare, then the piece.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DriftAwayUntilFar161C:
.a8
.i8
    CALL AnimateThenDrift161C
    CALL VecSideOfPlayer
    and #$01
    eor #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$6C
    bcc DriftAwayUntilFar161C_at0
    lda #$02
    sta OBJ_STATE,x
DriftAwayUntilFar161C_at0:
    jmp CheckGroundAhead161C

; @original LandThenNextSubstate161C 70:B97D
; WHAT IT DOES: Falls and lands with probe height 4, stepping the substate on when it lands (Stage 0E's overlay).
; HOW: StopOnLanding's carry, INC.
; Entry: X the object; Y and C as the caller left them (the routines called take them). Exit: X kept; no caller reads
; more (it ends an object's handler).
LandThenNextSubstate161C:
.a8
.i8
    lda #$04
    CALL VecStopOnLanding
    bcc LandThenNextSubstate161C_at0
    inc OBJ_SUBSTATE,x
LandThenNextSubstate161C_at0:
    rts

; @original StepTowardUntilNear161C 70:BC1A
; WHAT IT DOES: Moves (ListByStateThenProbe161C) facing by its side of the player with OBJ_WORK_E the same, goes to
; state 5 once the player is less than $4C away, then counts down (CountDownToState6_161C) (Stage 0E's overlay).
; HOW: A call, SideOfPlayer, DistanceXToPlayer and a compare, then the piece.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StepTowardUntilNear161C:
.a8
.i8
    CALL ListByStateThenProbe161C
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$4C
    bcs StepTowardUntilNear161C_at0
    lda #$05
    sta OBJ_STATE,x
StepTowardUntilNear161C_at0:
    jmp CountDownToState6_161C

; @original CountDownToState6_161C 70:BC7F
; WHAT IT DOES: Counts OBJ_WORK_D down; once it is 0 goes to state 6, substate 0 (Stage 0E's overlay).
; HOW: DEC or stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountDownToState6_161C:
.a8
.i8
    lda OBJ_WORK_D,x
    beq CountDownToState6_161C_at0
    dec OBJ_WORK_D,x
    rts
CountDownToState6_161C_at0:
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original StepAwayUntilFar161C 70:BC91
; WHAT IT DOES: Moves (ListByStateThenProbe161C) facing by its side of the player with OBJ_WORK_E away from the
; player, goes to state 4 once the player is $6C or more away, then counts down (CountDownToState6_161C) (Stage
; 0E's overlay).
; HOW: A call, SideOfPlayer and its flip, DistanceXToPlayer and a compare, then the piece.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StepAwayUntilFar161C:
.a8
.i8
    CALL ListByStateThenProbe161C
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$6C
    bcc StepAwayUntilFar161C_at0
    lda #$04
    sta OBJ_STATE,x
StepAwayUntilFar161C_at0:
    jmp CountDownToState6_161C

; @original AlternateSubstate1Or2_161C 70:BCC8
; WHAT IT DOES: Restarts the animation and goes to substate 1 or 2 by OBJ_WORK_G's bit 0, counting OBJ_WORK_G up
; (Stage 0E's overlay).
; HOW: Stores, an AND and INC.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
AlternateSubstate1Or2_161C:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_WORK_G,x
    and #$01
    inc a
    sta OBJ_SUBSTATE,x
    inc OBJ_WORK_G,x
    rts

; @original FindObjectNear161C 70:BFDA
; WHAT IT DOES: Looks through slots 1 to $F for an object on the first screen whose hit box point (its X plus
; OBJ_HITBOX_DX turned by its facing) is less than $3C across and $30 up or down from this object; the first found
; goes in OBJ_WORK_L (Stage 0E's overlay).
; HOW: A loop over Y with absolute differences of the low bytes.
; Entry: X the object. Exit: C set (true) with one found, its slot in OBJ_WORK_L; its caller (HitCheckByState161C)
; reads C only.
FindObjectNear161C:
.a8
.i8
    ldy #$01
FindObjectNear161C_at4:
    lda OBJ_KIND,y
    bne @fr12
    jmp FindObjectNear161C_at0
@fr12:
    LDWY OBJ_X, 1
    OPWY ora, OBJ_Y, 1
    bne FindObjectNear161C_at0
    lda OBJ_HITBOX_DX,y
    sta <zTemp00
    lda OBJ_FACING_LEFT,y
    beq FindObjectNear161C_at1
    lda <zTemp00
    eor #$FF
    inc a
    sta <zTemp00
FindObjectNear161C_at1:
    LDWY OBJ_X, 0
    clc
    adc <zTemp00
    sec
    OPWX sbc, OBJ_X, 0
    bcs FindObjectNear161C_at2
    eor #$FF
    inc a
FindObjectNear161C_at2:
    cmp #$3C
    bcs FindObjectNear161C_at0
    LDWY OBJ_Y, 0
    sec
    OPWX sbc, OBJ_Y, 0
    bcs FindObjectNear161C_at3
    eor #$FF
    inc a
FindObjectNear161C_at3:
    cmp #$30
    bcs FindObjectNear161C_at0
    tya
    sta OBJ_WORK_L,x
    sec
    rts
FindObjectNear161C_at0:
    iny
    cpy #$10
    bcs @fr11
    jmp FindObjectNear161C_at4
@fr11:
    clc
    rts

; @original WaitLevelWithPlayer161D 71:C089
; WHAT IT DOES: Turns by its side of the player; in substate 0 animates, and once the player is less than $18 away
; along Y restarts the animation and steps the substate on; in any other substate runs StartKind4BAtListEnd161D
; (Stage 0E's overlay).
; HOW: SideOfPlayer, StepObjectFrames with the list at $C0B2, DistanceYToPlayer and a compare.
; 16-bit: the list pointer is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WaitLevelWithPlayer161D:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda OBJ_SUBSTATE,x
    bne StartKind4BAtListEnd161D
    rep #$20
    .a16
    lda #.loword(WaitLevelWithPlayer161DList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecDistanceYToPlayer
    cmp #$18
    bcs WaitLevelWithPlayer161D_at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
WaitLevelWithPlayer161D_at0:
    rts

; @original StartKind4BAtListEnd161D 71:C0BD
; WHAT IT DOES: Animates; when the list ends, starts an object of kind $4B at its place in slot $12 and steps the
; state on, substate 0 (Stage 0E's overlay).
; HOW: StepObjectFrames with the list at $C0DB, ClearObjectInY and StartObjectAtPlace, stores.
; 16-bit: the list pointer is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartKind4BAtListEnd161D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(StartKind4BAtListEnd161DList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne StartKind4BAtListEnd161D_at0
    ldy #$12
    CALL VecClearObjectInY
    lda #$4B
    CALL VecStartObjectAtPlace
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
StartKind4BAtListEnd161D_at0:
    rts

; @original CountDownThenState3_161D 71:C0F0
; WHAT IT DOES: Every eighth count of OBJ_WORK_E plays sound $22 when on the first screen; counts OBJ_WORK_K down,
; at zero restarts the animation with OBJ_WORK_K $C0 in state 3, substate 4, else runs HeadForPointByArg161D (Stage
; 0E's overlay).
; HOW: An AND, SoundIfOnFirstScreen, DEC, stores or the branch.
; Entry: X the object; Y as the caller left it (the sound saves it). Exit: X kept; no caller reads more (it ends an
; object's handler).
CountDownThenState3_161D:
.a8
.i8
    lda OBJ_WORK_E,x
    and #$07
    bne CountDownThenState3_161D_at0
    lda #$22
    CALL VecSoundIfOnFirstScreen
CountDownThenState3_161D_at0:
    dec OBJ_WORK_K,x
    bne HeadForPointByArg161D
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$C0
    sta OBJ_WORK_K,x
    lda #$03
    sta OBJ_STATE,x
    lda #$04
    sta OBJ_SUBSTATE,x
    rts

; @original HeadForPointByArg161D 71:C117
; WHAT IT DOES: Turns by its side of the player and animates, moves at angle OBJ_WORK_F with speed OBJ_WORK_G-H,
; turns that angle four steps toward a point OBJ_START_ARG picks (a level place less the scroll's Y), and speeds up
; by $18/256 to $240 while within 4 of the point's angle, else slows by $10/256 to $E0 (Stage 0E's overlay).
; HOW: SideOfPlayer, StepObjectFrames with the list at $C1D0, SetVelocityFromAngle and ApplyVelocity, a four-byte
; table read less ScrollYLo and ScrollYHiScreen, AngleToPoint, TurnAngleToward (multiples of 4), 16-bit adds and
; subtracts.
; 16-bit: the list pointer and point X/Y are 16-bit stores; the point's Y less ScrollY and ScrollYHiScreen (separate byte arrays) and the speed G-H stay byte ops.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
HeadForPointByArg161D:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
    .a16
    lda #.loword(HeadForPointByArg161DList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_H,x
    sta <zTemp00
    lda OBJ_WORK_G,x
    sta <zTemp01
    lda OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_START_ARG,x
    asl a
    asl a
    tay
    rep #$20
    .a16
    lda HeadForPointByArg161DPoints,y
    sta <zTemp08
    sep #$20
    .a8
    lda HeadForPointByArg161DPoints+2,y
    sec
    sbc ScrollY
    sta <zTemp0A
    lda HeadForPointByArg161DPoints+3,y
    sec
    sbc ScrollYHiScreen
    sta <zTemp0B
    CALL VecAngleToPoint
    sta <zTemp02
    lda #$04
    sta <zTemp00
    lda OBJ_WORK_F,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FC
    sta OBJ_WORK_F,x
    sec
    sbc <zTemp02
    clc
    adc #$04
    cmp #$08
    bcs HeadForPointByArg161D_at0
    lda OBJ_WORK_G,x
    cmp #$02
    bcc HeadForPointByArg161D_at1
    lda OBJ_WORK_H,x
    cmp #$40
    bcc HeadForPointByArg161D_at1
    lda #$02
    sta OBJ_WORK_G,x
    lda #$40
    sta OBJ_WORK_H,x
    rts
HeadForPointByArg161D_at1:
    lda OBJ_WORK_H,x
    clc
    adc #$18
    sta OBJ_WORK_H,x
    lda OBJ_WORK_G,x
    adc #$00
    sta OBJ_WORK_G,x
HeadForPointByArg161D_at3:
    rts
HeadForPointByArg161D_at0:
    lda OBJ_WORK_G,x
    bne HeadForPointByArg161D_at2
    lda OBJ_WORK_H,x
    cmp #$E0
    bcc HeadForPointByArg161D_at3
HeadForPointByArg161D_at2:
    lda OBJ_WORK_H,x
    sec
    sbc #$10
    sta OBJ_WORK_H,x
    lda OBJ_WORK_G,x
    sbc #$00
    sta OBJ_WORK_G,x
    rts

; @original ClearHoldSetRise161D 71:C1FB
; WHAT IT DOES: Clears OBJ_WORK_N (the hold of HoldPlayerOnLightHit161D), sets OBJ_WORK_K $C0 and Y speed $FC00 and
; steps the substate on (Stage 0E's overlay).
; HOW: Stores and INC.
; 16-bit: the Y speed $FC00 is one 16-bit store (Y the slot doubled).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ClearHoldSetRise161D:
.a8
.i8
    stz OBJ_WORK_N,x
    lda #$C0
    sta OBJ_WORK_K,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FC00
    sta OBJ_VY,y
    sep #$20
    .a8
    inc OBJ_SUBSTATE,x
    rts

; @original MoveWhileAbovePlayer161D 71:C243
; WHAT IT DOES: Animates, runs HoldPlayerOnLightHit161D and moves; once it holds the player sets OBJ_WORK_D $30 and
; substate 5; otherwise, when it is not above the player or OBJ_WORK_D counts down to zero, restarts the animation
; with OBJ_WORK_D $18 and steps the substate on (Stage 0E's overlay).
; HOW: StepObjectFrames with the list at $C238, a call, ApplyVelocity, a test of OBJ_WORK_N, SideOfPlayer's bit 1,
; DEC.
; 16-bit: the list pointer is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
MoveWhileAbovePlayer161D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(RiseFacingByArg161DList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    jsr HoldPlayerOnLightHit161D
    CALL VecApplyVelocity
    lda OBJ_WORK_N,x
    beq MoveWhileAbovePlayer161D_at0
    lda #$30
    sta OBJ_WORK_D,x
    lda #$05
    sta OBJ_SUBSTATE,x
    rts
MoveWhileAbovePlayer161D_at0:
    CALL VecSideOfPlayer
    and #$02
    beq MoveWhileAbovePlayer161D_at1
    dec OBJ_WORK_D,x
    bne MoveWhileAbovePlayer161D_at2
MoveWhileAbovePlayer161D_at1:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$18
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
MoveWhileAbovePlayer161D_at2:
    rts

; @original HeadForPointThenState2_161D 71:C292
; WHAT IT DOES: Runs HeadForPointByArg161D and counts OBJ_WORK_D down; at zero goes to state 2, substate 0 (Stage
; 0E's overlay).
; HOW: A call, DEC, stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
HeadForPointThenState2_161D:
.a8
.i8
    jsr HeadForPointByArg161D
    dec OBJ_WORK_D,x
    bne HeadForPointThenState2_161D_at0
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
HeadForPointThenState2_161D_at0:
    rts

; @original RiseFacingByArg161D 71:C2D5
; WHAT IT DOES: Animates, runs HoldPlayerOnLightHit161D, faces as OBJ_START_ARG picks and moves up a pixel; counts
; OBJ_WORK_D down and at zero restarts the animation and steps the substate on (Stage 0E's overlay).
; HOW: StepObjectFrames with the list at $C238, a call, a table read, ApplyVelocityY with speed $FF00, DEC.
; 16-bit: the list pointer and the Y speed $FF00 are 16-bit stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RiseFacingByArg161D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(RiseFacingByArg161DList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    jsr HoldPlayerOnLightHit161D
    ldy OBJ_START_ARG,x
    lda RiseFacingByArg161DFacings,y
    sta OBJ_FACING_LEFT,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FF00
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseFacingByArg161D_at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
RiseFacingByArg161D_at0:
    rts

; @original LaunchPlayerAtStep3_161D 71:C30A
; WHAT IT DOES: Before animation step 3 runs HoldPlayerOnLightHit161D; animates, and when the list moves to step 3
; gives the player an X speed OBJ_START_ARG picks and Y speed $F900; when the list ends sets OBJ_WORK_D $40 and
; substate 3 (Stage 0E's overlay).
; HOW: A compare of OBJ_ANIM_STEP, StepObjectFrames with the list at $C351 and its flags, stores into slot 0's
; speed.
; 16-bit: the list pointer, slot 0's X speed (table word) and Y speed $F900 are 16-bit.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LaunchPlayerAtStep3_161D:
.a8
.i8
    lda OBJ_ANIM_STEP,x
    cmp #$03
    bcs LaunchPlayerAtStep3_161D_at0
    jsr HoldPlayerOnLightHit161D
LaunchPlayerAtStep3_161D_at0:
    rep #$20
    .a16
    lda #.loword(LaunchPlayerAtStep3_161DList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq LaunchPlayerAtStep3_161D_at1
    bcc LaunchPlayerAtStep3_161D_at2
    lda OBJ_ANIM_STEP,x
    cmp #$03
    bne LaunchPlayerAtStep3_161D_at2
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
    .a16
    lda LaunchPlayerAtStep3_161DSpeeds,y
    sta OBJ_VX
    lda #$F900
    sta OBJ_VY
    sep #$20
    .a8
    rts
LaunchPlayerAtStep3_161D_at1:
    lda #$40
    sta OBJ_WORK_D,x
    lda #$03
    sta OBJ_SUBSTATE,x
LaunchPlayerAtStep3_161D_at2:
    rts

; @original HoldPlayerOnLightHit161D 71:C507
; WHAT IT DOES: Outside sub-mode 4: with OBJ_WORK_N clear, a hit of 1 to 4 taken this frame stores the player's X
; and Y offsets from the object in OBJ_WORK_O-P and sets OBJ_WORK_N; with OBJ_WORK_N set, puts the player at the
; object's place moved by those offsets, steps the X offset a pixel toward the value OBJ_START_ARG picks and the Y
; offset toward $20, gives the player slot $16's X speed and Y speed $FF00, and forces its pad to 0 for 2 frames
; (Stage 0E's overlay).
; HOW: Low-byte subtracts from slot 0; CopyObjectPlace into slot 0, the offsets as its speed high bytes and
; ApplyVelocity, steps of +1 or -1 by sign, stores into slot 0's OBJ_WORK_E (OBJ_PAD_FORCE_FRAMES) and OBJ_WORK_F
; (OBJ_PAD_FORCED).
; 16-bit: slot 0's X speed (copied from slot 22) and Y speed $FF00 are 16-bit; the offsets and low-byte subtracts stay bytes.
; Entry: X the object. Exit: X kept; its callers read nothing more.
HoldPlayerOnLightHit161D:
.a8
.i8
    lda <zGameSubMode
    cmp #$04
    beq HoldPlayerOnLightHit161D_at0
    lda OBJ_WORK_N,x
    bne HoldPlayerOnLightHit161D_at1
    lda OBJ_HIT_TAKEN,x
    beq HoldPlayerOnLightHit161D_at0
    cmp #$05
    bcs HoldPlayerOnLightHit161D_at0
    lda OBJ_X
    sec
    OPWX sbc, OBJ_X, 0
    sta OBJ_WORK_O,x
    lda OBJ_Y
    sec
    OPWX sbc, OBJ_Y, 0
    sta OBJ_WORK_P,x
    lda #$01
    sta OBJ_WORK_N,x
HoldPlayerOnLightHit161D_at0:
    rts
HoldPlayerOnLightHit161D_at1:
    ldy #$00
    CALL VecCopyObjectPlace
    lda OBJ_WORK_O,x
    sta OBJ_VX+1
    lda OBJ_WORK_P,x
    sta OBJ_VY+1
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldy OBJ_START_ARG,x
    lda OBJ_WORK_O,x
    clc
    adc HoldPlayerOnLightHit161DTargets,y
    beq HoldPlayerOnLightHit161D_at2
    rol a
    rol a
    and #$01
    tay
    lda OBJ_WORK_O,x
    clc
    adc HoldPlayerOnLightHit161DSteps,y
    sta OBJ_WORK_O,x
HoldPlayerOnLightHit161D_at2:
    lda OBJ_WORK_P,x
    sec
    sbc #$20
    beq HoldPlayerOnLightHit161D_at3
    rol a
    rol a
    and #$01
    tay
    lda OBJ_WORK_P,x
    clc
    adc HoldPlayerOnLightHit161DSteps,y
    sta OBJ_WORK_P,x
HoldPlayerOnLightHit161D_at3:
    rep #$20
    .a16
    lda OBJ_VX+44
    sta OBJ_VX
    lda #$FF00
    sta OBJ_VY
    sep #$20
    .a8
    lda #$02
    sta OBJ_WORK_E
    stz OBJ_WORK_F
    rts

; @original SubstateByCount161D 71:C701
; WHAT IT DOES: Restarts the animation and goes to the substate a table gives by OBJ_WORK_G's low three bits,
; counting OBJ_WORK_G up (Stage 0E's overlay).
; HOW: Stores, a table read, INC.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SubstateByCount161D:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_WORK_G,x
    and #$07
    tay
    lda SubstateByCount161DSubstates,y
    sta OBJ_SUBSTATE,x
    inc OBJ_WORK_G,x
    rts

; @original SpeedByFacing161D 71:C78D
; WHAT IT DOES: Sets the X speed by the facing and steps the substate on (Stage 0E's overlay).
; HOW: A word table read by OBJ_FACING_LEFT, INC.
; 16-bit: the X speed is one 16-bit table load and store (X doubled, saved on the stack).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SpeedByFacing161D:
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
    lda SpeedByFacing161DSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    inc OBJ_SUBSTATE,x
    rts

; @original StartDelayedFallByArg161E 71:C925
; WHAT IT DOES: In state 0 starts the object with attribute $10, frame $74 plus OBJ_START_ARG and a wait in
; OBJ_WORK_D by OBJ_START_ARG; in any other state runs FallSpawningKind9B161E (Stage 0E's overlay).
; HOW: LoadObjectRecord, a table read, an add.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartDelayedFallByArg161E:
.a8
.i8
    lda OBJ_STATE,x
    bne FallSpawningKind9B161E
    CALL VecLoadObjectRecord
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    ldy OBJ_START_ARG,x
    lda StartDelayedFallByArg161EWaits,y
    sta OBJ_WORK_D,x
    tya
    clc
    adc #$74
    sta OBJ_FRAME,x
    rts

; @original FallSpawningKind9B161E 71:C949
; WHAT IT DOES: Counts OBJ_WORK_D down; once it is 0 adds $10/256 to the Y speed and moves down by it, and when
; zWaveCounter's low three bits equal OBJ_START_ARG starts an object of kind $9B at its place in a free slot from
; $30, with its facing, moved once by a pixel offset OBJ_START_ARG picks, turned by the facing (Stage 0E's
; overlay).
; HOW: DEC, a 16-bit add, ApplyVelocityY, FindFreeSlotFrom30, StartObjectAtPlace, two table reads into the new
; object's speed high bytes, SXY around NegateVelocityX and ApplyVelocity.
; 16-bit: the Y speed add is one 16-bit ADC; the new object's speed high bytes stay byte stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallSpawningKind9B161E:
.a8
.i8
    lda OBJ_WORK_D,x
    beq FallSpawningKind9B161E_at0
    dec OBJ_WORK_D,x
    rts
FallSpawningKind9B161E_at0:
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_VY,y
    adc #$0010
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    lda <zWaveCounter
    and #$07
    cmp OBJ_START_ARG,x
    bne FallSpawningKind9B161E_at1
    CALL VecFindFreeSlotFrom30
    bcc FallSpawningKind9B161E_at1
    lda #$9B
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    phx
    lda OBJ_START_ARG,x
    asl a
    tax
    lda FallSpawningKind9B161EOffsets,x
    STWY OBJ_VX, 1
    lda FallSpawningKind9B161EOffsets+1,x
    STWY OBJ_VY, 1
    SXY_KEEP
    lda OBJ_FACING_LEFT,x
    beq FallSpawningKind9B161E_at2
    CALL VecNegateVelocityX
FallSpawningKind9B161E_at2:
    CALL VecApplyVelocity
    SXY_KEEP
    plx
FallSpawningKind9B161E_at1:
    rts

; @original CountDownSpawning161E 71:CA77
; WHAT IT DOES: Counts OBJ_WORK_E down; past 0 runs Frame5NextState161E; at $20 and every eighth count below it
; runs into StartKindA2AtCountHeight161E (Stage 0E's overlay).
; HOW: DEC, compares with $FF and $21, an AND of the low three bits.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountDownSpawning161E:
.a8
.i8
    dec OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    cmp #$FF
    beq Frame5NextState161E
    cmp #$21
    bcs Frame5NextState161E_ret
    and #$07
    bne Frame5NextState161E_ret

; @original StartKindA2AtCountHeight161E 71:CA89
; WHAT IT DOES: Starts an object of kind $A2 at its place in a free slot from $30, its Y low byte from a table by
; OBJ_WORK_E over 8; the piece CountDownSpawning161E runs into and CountDownThenSpreadStates161E jumps to (Stage
; 0E's overlay).
; HOW: FindFreeSlotFrom30, StartObjectAtPlace, a table read by OBJ_WORK_E shifted right three times.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartKindA2AtCountHeight161E:
.a8
.i8
    CALL VecFindFreeSlotFrom30
    bcc Frame5NextState161E_ret
    lda #$A2
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_E,x
    lsr a
    lsr a
    lsr a
    phx
    tax
    lda CountDownSpawning161EHeights,x
    STWY OBJ_Y, 0
    plx
    rts

; @original Frame5NextState161E 71:CAA3
; WHAT IT DOES: Sets frame 5, steps the state on and clears OBJ_WORK_E (Stage 0E's overlay).
; HOW: Stores and INC.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
Frame5NextState161E:
.a8
.i8
    lda #$05
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
    stz OBJ_WORK_E,x
Frame5NextState161E_ret:
    rts

; @original SinkSpawningKindA2_161E 71:CAAF
; WHAT IT DOES: With OBJ_WORK_E 0 fills its tile block (FillFourColumns161E); adds 2/256 to the Y speed and moves
; down, counts OBJ_WORK_E up and every 64 counts steps the frame on to at most 7; is a block $19 wide and $36 high
; the player can stand on; every eighth count starts an object of kind $A2 in a free slot from $30 at its place
; plus 8 to $17 across and $18 to $27 down at random; is cleared once its Y high byte is not 0 (Stage 0E's
; overlay).
; HOW: A call, a 16-bit add, ApplyVelocityY, INC, ContactWithPlayer, FindFreeSlotFrom30, StartObjectAtPlace,
; NextRandom twice and 16-bit adds to the new object's place.
; 16-bit: the Y speed add and the two place adds (zero-extended zTemp00, zTemp01) are 16-bit ADCs; the high-byte test stays a byte test.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SinkSpawningKindA2_161E:
.a8
.i8
    lda OBJ_WORK_E,x
    bne SinkSpawningKindA2_161E_at0
    CALL FillFourColumns161E
SinkSpawningKindA2_161E_at0:
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_VY,y
    adc #$0002
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    inc OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    and #$3F
    bne SinkSpawningKindA2_161E_at1
    inc OBJ_FRAME,x
    lda OBJ_FRAME,x
    cmp #$08
    bne SinkSpawningKindA2_161E_at1
    dec OBJ_FRAME,x
SinkSpawningKindA2_161E_at1:
    lda #$19
    sta <zTemp08
    lda #$36
    sta <zTemp09
    CALL ContactWithPlayer
    lda OBJ_WORK_E,x
    and #$07
    beq @fr10
    jmp SinkSpawningKindA2_161E_at2
@fr10:
    CALL VecFindFreeSlotFrom30
    bcs @fr9
    jmp SinkSpawningKindA2_161E_at2
@fr9:
    lda #$A2
    CALL VecStartObjectAtPlace
    CALL VecNextRandom
    and #$0F
    clc
    adc #$08
    sta <zTemp00
    CALL VecNextRandom
    and #$0F
    clc
    adc #$18
    sta <zTemp01
    tya
    asl a
    tay
    rep #$20
    .a16
    lda <zTemp00
    and #$00FF
    clc
    adc OBJ_X,y
    sta OBJ_X,y
    lda <zTemp01
    and #$00FF
    clc
    adc OBJ_Y,y
    sta OBJ_Y,y
    sep #$20
    .a8
SinkSpawningKindA2_161E_at2:
    LDWX OBJ_Y, 1
    bne @fr8
    jmp Frame5NextState161E_ret
@fr8:
    JUMP VecClearObject

; @original WaitPlayerNearThenCount161E 71:CB8C
; WHAT IT DOES: Runs DrawColumnWhenReady161E; with OBJ_WORK_D 2 and the player less than $24 away along X, sets
; OBJ_WORK_E $21 and steps the state on (Stage 0E's overlay).
; HOW: A call, compares, DistanceXToPlayer.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WaitPlayerNearThenCount161E:
.a8
.i8
    CALL DrawColumnWhenReady161E
    lda OBJ_WORK_D,x
    cmp #$02
    beq @fr7
    jmp Frame5NextState161E_ret
@fr7:
    CALL VecDistanceXToPlayer
    cmp #$24
    bcc @fr6
    jmp Frame5NextState161E_ret
@fr6:
    lda #$21
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
    rts

; @original SinkAsSlopedBlock161E 71:CBE8
; WHAT IT DOES: On its first frame sets Y low $9A, moves left a pixel, sets frame 9, starts list channel 1 as kind
; 2 with list $85 plus bits 2 and 3 of OBJ_START_ARG and sends sound command $86, and with OBJ_WORK_G negative
; clears SaveBuffer+$6B to +$6E (bytes of the backup file in RAM with no names of their own). Then each frame adds
; 2/256 to its Y speed and moves down, steps the frame on every 64 counts of OBJ_WORK_E (moving down 4 at frame $0A
; and $18 at $0B, cleared past $0B), and is a block the player can stand on whose height follows the player's X
; distance by a slope set by the frame, with no wall push (Stage 0E's overlay).
; HOW: Stores, StartListChannelKind2, SoundCommand, a 16-bit add, ApplyVelocityY, INC; per frame OBJ_HITBOX_DX 7 or
; 4, DistanceXToPlayer signed by SideOfPlayer, clamps or a division by 5 by subtract loop, ContactWithPlayer,
; zPlayerPush bits 1 and 2 cleared and zPlayerPushDepth 0.
; 16-bit: the Y speed add is one 16-bit ADC; Y low and X low byte ops stay bytes.
; Entry: X the object; Y as the caller left it (the sound saves it). Exit: X kept; no caller reads more (it ends an
; object's handler).
SinkAsSlopedBlock161E:
.a8
.i8
    lda OBJ_WORK_H,x
    bne SinkAsSlopedBlock161E_at0
    lda OBJ_WORK_E,x
    bne SinkAsSlopedBlock161E_at1
    lda #$9A
    STWX OBJ_Y, 0
    OPWX dec, OBJ_X, 0
    lda #$09
    sta OBJ_FRAME,x
    phx
    lda OBJ_START_ARG,x
    lsr a
    lsr a
    and #$03
    clc
    adc #$85
    ldx #$01
    CALL VecStartListChannelKind2
    plx
    lda #$86
    CALL VecSoundCommand
    lda OBJ_WORK_G,x
    bpl SinkAsSlopedBlock161E_at1
    lda #$00                        ; SaveBuffer is in BW-RAM bank $42 (A is dead here)
    sta f:SaveBuffer+$6B
    sta f:SaveBuffer+$6C
    sta f:SaveBuffer+$6D
    sta f:SaveBuffer+$6E
SinkAsSlopedBlock161E_at1:
    lda OBJ_WORK_E,x
    cmp #$01
    bne SinkAsSlopedBlock161E_at0
    inc OBJ_WORK_H,x
SinkAsSlopedBlock161E_at0:
    inc OBJ_WORK_E,x
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_VY,y
    adc #$0002
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    lda OBJ_WORK_E,x
    and #$3F
    bne SinkAsSlopedBlock161E_at2
    inc OBJ_FRAME,x
    lda OBJ_FRAME,x
    cmp #$0A
    beq SinkAsSlopedBlock161E_at3
    cmp #$0B
    bne SinkAsSlopedBlock161E_at2
    LDWX OBJ_Y, 0
    clc
    adc #$18
    STWX OBJ_Y, 0
    bra SinkAsSlopedBlock161E_at2
SinkAsSlopedBlock161E_at3:
    LDWX OBJ_Y, 0
    clc
    adc #$04
    STWX OBJ_Y, 0
SinkAsSlopedBlock161E_at2:
    lda OBJ_FRAME,x
    cmp #$0B
    beq SinkAsSlopedBlock161E_at4
    bcs SinkAsSlopedBlock161E_at5
    lda OBJ_FRAME,x
    cmp #$0A
    beq SinkAsSlopedBlock161E_at6
    jmp SinkAsSlopedBlock161E_at7
SinkAsSlopedBlock161E_at5:
    JUMP VecClearObject
SinkAsSlopedBlock161E_at4:
    lda #$07
    sta OBJ_HITBOX_DX,x
    CALL VecDistanceXToPlayer
    sta OBJ_WORK_F,x
    CALL VecSideOfPlayer
    lsr a
    bcc SinkAsSlopedBlock161E_at8
    lda #$00
    sbc OBJ_WORK_F,x
    sta OBJ_WORK_F,x
    bra SinkAsSlopedBlock161E_at9
SinkAsSlopedBlock161E_at8:
    lda OBJ_WORK_F,x
    cmp #$16
    bcc SinkAsSlopedBlock161E_at10
    lda #$2C
    sec
    sbc OBJ_WORK_F,x
    sta OBJ_WORK_F,x
SinkAsSlopedBlock161E_at10:
    lda OBJ_WORK_F,x
    cmp #$08
    bcc SinkAsSlopedBlock161E_at9
    lda #$08
    sta OBJ_WORK_F,x
SinkAsSlopedBlock161E_at9:
    lda OBJ_WORK_F,x
    clc
    adc #$3D
    sta <zTemp09
    lda #$36
    sta <zTemp08
    bra SinkAsSlopedBlock161E_at11
SinkAsSlopedBlock161E_at6:
    lda #$07
    sta OBJ_HITBOX_DX,x
    CALL VecDistanceXToPlayer
    cmp #$20
    bcc SinkAsSlopedBlock161E_at12
    lda #$20
SinkAsSlopedBlock161E_at12:
    sta OBJ_WORK_F,x
    CALL VecSideOfPlayer
    lsr a
    bcc SinkAsSlopedBlock161E_at13
    lda #$00
    sbc OBJ_WORK_F,x
    sta OBJ_WORK_F,x
SinkAsSlopedBlock161E_at13:
    lda OBJ_WORK_F,x
    clc
    adc #$3D
    asl a
    ldy #$FF
SinkAsSlopedBlock161E_at14:
    iny
    sbc #$05
    bcs SinkAsSlopedBlock161E_at14
    tya
    clc
    adc #$0E
    sta <zTemp09
    lda #$36
    sta <zTemp08
    bra SinkAsSlopedBlock161E_at11
SinkAsSlopedBlock161E_at7:
    lda #$04
    sta OBJ_HITBOX_DX,x
    CALL VecDistanceXToPlayer
    sta OBJ_WORK_F,x
    CALL VecSideOfPlayer
    lsr a
    bcc SinkAsSlopedBlock161E_at15
    lda #$00
    sbc OBJ_WORK_F,x
    sta OBJ_WORK_F,x
SinkAsSlopedBlock161E_at15:
    lda OBJ_WORK_F,x
    clc
    adc #$3C
    ldy #$FF
SinkAsSlopedBlock161E_at16:
    iny
    sbc #$05
    bcs SinkAsSlopedBlock161E_at16
    tya
    clc
    adc #$1B
    sta <zTemp09
    lda #$38
    sta <zTemp08
SinkAsSlopedBlock161E_at11:
    CALL ContactWithPlayer
    lda <zPlayerPush
    and #$F9
    sta <zPlayerPush
    stz <zPlayerPushDepth
    rts

; @original HitCountdownThenTileRows161E 71:CF99
; WHAT IT DOES: In state 0 starts the object. In state 1, on a hit of exactly 5 sets the invulnerability timer $10
; and steps the frame down (to $36 when under $31); at $31 sends sound command $85 and steps the state on. In state
; 2 plays StepList161F_03A and on each new frame writes two VRAM words $0111 at the address OBJ_WORK_D picks,
; counting it up; at OBJ_WORK_D 7 starts an object of kind $C0 (sprite set 6, frame $36) at its place in a free
; slot from $30, sets its own frame 0, steps the state on and draws tile script 0, item $0F. In later states draws
; that tile script while its Y is from $FF80 to $FFFF (Stage 0E's overlay).
; HOW: DEC of the state for the branches; a compare of OBJ_HIT_TAKEN, DEC of the frame, SoundCommand; the list's
; carry, SelectVramWriteAddress, a word table read, SelectVramData, ST1/ST2; FindFreeSlotFrom30,
; StartObjectAtPlace; DrawTileScript.
; 16-bit: the Y test is one 16-bit compare with $FF80.
; Entry: X the object; Y as the caller left it (the sound saves it). Exit: X kept; no caller reads more (it ends an
; object's handler).
HitCountdownThenTileRows161E:
.a8
.i8
    lda OBJ_STATE,x
    bne HitCountdownThenTileRows161E_at0
    JUMP VecLoadObjectRecord
HitCountdownThenTileRows161E_at0:
    dec a
    bne HitCountdownThenTileRows161E_at1
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bne HitCountdownThenTileRows161E_at2
    lda #$10
    sta OBJ_INVULN_TIMER,x
    dec OBJ_FRAME,x
    lda OBJ_FRAME,x
    cmp #$31
    beq HitCountdownThenTileRows161E_at3
    bcs HitCountdownThenTileRows161E_at2
    lda #$36
    sta OBJ_FRAME,x
HitCountdownThenTileRows161E_at2:
    rts
HitCountdownThenTileRows161E_at3:
    lda #$85
    CALL VecSoundCommand
    inc OBJ_STATE,x
    rts
HitCountdownThenTileRows161E_at1:
    dec a
    bne HitCountdownThenTileRows161E_at4
    CALL StepList161F_03A
    bcc HitCountdownThenTileRows161E_at2
    lda OBJ_WORK_D,x
    cmp #$07
    beq HitCountdownThenTileRows161E_at5
    CALL HitCountdownThenTileRowsDraw161E      ; the video half: two VRAM words $0111 at the address OBJ_WORK_D picks
    inc OBJ_WORK_D,x
    rts
HitCountdownThenTileRows161E_at5:
    CALL VecFindFreeSlotFrom30
    bcc HitCountdownThenTileRows161E_at6
    lda #$C0
    CALL VecStartObjectAtPlace
    lda #$06
    sta OBJ_SPRITE_SET,y
    lda #$36
    sta OBJ_FRAME,y
    stz OBJ_FRAME,x
HitCountdownThenTileRows161E_at6:
    inc OBJ_STATE,x
    bra HitCountdownThenTileRows161E_at7
HitCountdownThenTileRows161E_at4:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_Y,y
    cmp #$FF80
    sep #$20
    .a8
    bcc HitCountdownThenTileRows161E_at2
HitCountdownThenTileRows161E_at7:
    lda #$0F
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original StartOnly161F 71:D292
; WHAT IT DOES: In state 0 starts the object; in any other state does nothing (Stage 0E's overlay).
; HOW: LoadObjectRecord.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartOnly161F:
.a8
.i8
    lda OBJ_STATE,x
    bne StartOnly161F_at0
    CALL VecLoadObjectRecord
StartOnly161F_at0:
    rts

; @original CopySlotsFlipped161F 71:D29B
; WHAT IT DOES: In state 0 starts the object with frame 0 and animation timer 9. Otherwise: with the scroll on
; screen 0 or 4 clears itself and every slot after it to $4E (ClearSlotsToEnd161F); with the scroll in the window
; of ScrollInWindow161F runs AnimateCopyOfPlayer161F; else fills the slots after it, to $4E, with flipped copies of
; the objects in slots 0 to $F that IsCopiedSlot161F passes (CopySlotSpriteFlipped161F), the rest blanked
; (BlankFramesToEnd161F) (Stage 0E's overlay).
; HOW: LoadObjectRecord and stores, or compares of ScrollXHiScreen, a call's carry, a loop of X over the slots
; after it and Y over 0 to $F, X kept on the stack.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CopySlotsFlipped161F:
.a8
.i8
    lda OBJ_STATE,x
    bne CopySlotsFlipped161F_at0
    CALL VecLoadObjectRecord
    stz OBJ_FRAME,x
    lda #$09
    sta OBJ_ANIM_TIMER,x
    rts
CopySlotsFlipped161F_at0:
    lda ScrollXHiScreen
    cmp #$04
    beq ClearSlotsToEnd161F
    cmp #$00
    beq ClearSlotsToEnd161F
    jsr ScrollInWindow161F
    bcc CopySlotsFlipped161F_at1
    jmp AnimateCopyOfPlayer161F
CopySlotsFlipped161F_at1:
    phx
    inx
    ldy #$00
CopySlotsFlipped161F_at3:
    jsr CopySlotSpriteFlipped161F
    bcc CopySlotsFlipped161F_at2
    inx
    cpx #$4F
    beq RestoreXReturn161F
CopySlotsFlipped161F_at2:
    iny
    cpy #$10
    beq BlankFramesToEnd161F
    bra CopySlotsFlipped161F_at3

; @original RestoreXReturn161F 71:D2D3
; WHAT IT DOES: Takes X back from the stack and returns: the end of CopySlotsFlipped161F's loops (Stage 0E's
; overlay).
; HOW: PLX and RTS.
; Entry: the object's slot on the stack. Exit: X that slot.
RestoreXReturn161F:
.a8
.i8
    plx
    rts

; @original ClearSlotsToEnd161F 71:D2D5
; WHAT IT DOES: Clears the object in X and every slot after it to $4E (Stage 0E's overlay).
; HOW: A loop of ClearObjectInY.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ClearSlotsToEnd161F:
.a8
.i8
    txa
    tay
ClearSlotsToEnd161F_at0:
    CALL VecClearObjectInY
    iny
    cpy #$4F
    bne ClearSlotsToEnd161F_at0
    rts

; @original BlankFramesToEnd161F 71:D2E0
; WHAT IT DOES: Sets frame 0 in slot X and every slot after it to $4E, then takes X back (RestoreXReturn161F)
; (Stage 0E's overlay).
; HOW: A loop of stores.
; Entry: X the first slot to blank; the object's slot on the stack. Exit: X the object (pulled).
BlankFramesToEnd161F:
.a8
.i8
    stz OBJ_FRAME,x
    inx
    cpx #$4F
    beq RestoreXReturn161F
    bra BlankFramesToEnd161F

; @original ScrollInWindow161F 71:D2EA
; WHAT IT DOES: Says whether the scroll is on screen 1 with ScrollXLo from $A8 to $E7 (Stage 0E's overlay).
; HOW: Compares of ScrollXHiScreen and ScrollXLo.
; Entry: none. Exit: C set (true) with the scroll in the window; its caller reads C only.
ScrollInWindow161F:
.a8
.i8
    lda ScrollXHiScreen
    cmp #$01
    bne ScrollInWindow161F_at0
    lda ScrollX
    cmp #$A8
    bcc ScrollInWindow161F_at0
    cmp #$E8
    bcs ScrollInWindow161F_at0
    sec
    rts
ScrollInWindow161F_at0:
    clc
    rts

; @original AnimateCopyOfPlayer161F 71:D300
; WHAT IT DOES: Gives the slot after the object a frame by its animation step and sprite set 8, steps the animation
; by the table's holds (back to step 0 and hold 9 at a hold of 0), copies the player's place to that slot flipped
; (CopyPlaceFlipped161F) and turns it the other way, then blanks the slots after it (BlankFramesToEnd161F) (Stage
; 0E's overlay).
; HOW: Table reads by twice OBJ_ANIM_STEP, DEC of OBJ_ANIM_TIMER, a call with Y 0, an EOR of the facing.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
AnimateCopyOfPlayer161F:
.a8
.i8
    lda OBJ_ANIM_STEP,x
    asl a
    tay
    lda AnimateCopyOfPlayer161FSteps+1,y
    sta OBJ_FRAME+1,x
    lda #$08
    sta OBJ_SPRITE_SET+1,x
    dec OBJ_ANIM_TIMER,x
    bne AnimateCopyOfPlayer161F_at0
    inc OBJ_ANIM_STEP,x
    lda OBJ_ANIM_STEP,x
    asl a
    tay
    lda AnimateCopyOfPlayer161FSteps,y
    sta OBJ_ANIM_TIMER,x
    bne AnimateCopyOfPlayer161F_at0
    lda #$09
    sta OBJ_ANIM_TIMER,x
    stz OBJ_ANIM_STEP,x
AnimateCopyOfPlayer161F_at0:
    phx
    inx
    ldy #$00
    jsr CopyPlaceFlipped161F
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_FACING_LEFT,x
    inx
    bra BlankFramesToEnd161F

; @original CopySlotSpriteFlipped161F 71:D34B
; WHAT IT DOES: When IsCopiedSlot161F passes slot Y, takes slot X's hit box off and copies slot Y's frame and, with
; a frame, its sprite set, then runs into CopyPlaceFlipped161F; otherwise blanks slot X (BlankFrameClearCarry161F)
; (Stage 0E's overlay).
; HOW: A call, stores.
; Entry: X the slot to copy to, Y the slot copied. Exit: C set (true) when it was copied and flipped; X and Y kept.
CopySlotSpriteFlipped161F:
.a8
.i8
    jsr IsCopiedSlot161F
    bne @fr5
    jmp BlankFrameClearCarry161F
@fr5:
    stz OBJ_HITBOX_ON,x
    lda OBJ_FRAME,y
    sta OBJ_FRAME,x
    bne @fr4
    jmp BlankFrameClearCarry161F
@fr4:
    lda OBJ_SPRITE_SET,y
    sta OBJ_SPRITE_SET,x

; @original CopyPlaceFlipped161F 71:D361
; WHAT IT DOES: Copies slot Y's Y place to slot X; with it on the first screen from $50 down, copies the X place
; too and, with that on the first screen, gives slot X slot Y's attribute ORed with $10, sprite flip $80 and slot
; Y's facing, and moves it 8 right and 4 up; otherwise blanks slot X (BlankFrameClearCarry161F) (Stage 0E's
; overlay).
; HOW: Copies, compares, 16-bit adds.
; 16-bit: X and Y places are 16-bit copies and adds; the first-screen tests are the AND of the word with $FF00 (Z), and the attribute/flip/facing stores are done after the adds, which they do not depend on.
; Entry: X the slot to place, Y the slot copied. Exit: C set (true) when it was placed on the first screen; X and Y
; kept.
CopyPlaceFlipped161F:
.a8
.i8
    phy
    phx
    tya
    asl a
    tay
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_Y,y
    sta OBJ_Y,x
    and #$FF00
    sep #$20
    .a8
    beq @fr3
@blank:
    plx
    ply
    jmp BlankFrameClearCarry161F
@fr3:
    lda OBJ_Y,x
    cmp #$50
    bcc @blank
    rep #$20
    .a16
    lda OBJ_X,y
    sta OBJ_X,x
    and #$FF00
    sep #$20
    .a8
    bne @blank
    rep #$20
    .a16
    lda OBJ_X,x
    clc
    adc #$0008
    sta OBJ_X,x
    lda OBJ_Y,x
    clc
    adc #$FFFC
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    ply
    lda OBJ_SPRITE_ATTR,y
    ora #$10
    sta OBJ_SPRITE_ATTR,x
    lda #$80
    sta OBJ_SPRITE_FLIP,x
    lda OBJ_FACING_LEFT,y
    sta OBJ_FACING_LEFT,x
    sec
    rts

; @original BlankFrameClearCarry161F 71:D3BB
; WHAT IT DOES: Sets frame 0 and returns C clear (Stage 0E's overlay).
; HOW: A store and CLC.
; Entry: X the slot. Exit: C clear (false); X and Y kept.
BlankFrameClearCarry161F:
.a8
.i8
    stz OBJ_FRAME,x
    clc
    rts

; @original IsCopiedSlot161F 71:D3C0
; WHAT IT DOES: Says whether slot Y is copied: the player's slot 0, kinds 1 and 7, and with zCharacter not 0 kinds
; $0C and $12 (Stage 0E's overlay).
; HOW: Compares of OBJ_KIND.
; Entry: Y the slot. Exit: A 1 (true, Z clear) when it is one to copy, else 0 (Z set); its caller reads Z.
IsCopiedSlot161F:
.a8
.i8
    tya
    beq IsCopiedSlot161F_at0
    lda OBJ_KIND,y
    cmp #$01
    beq IsCopiedSlot161F_at0
    cmp #$07
    beq IsCopiedSlot161F_at0
    lda <zCharacter
    beq IsCopiedSlot161F_at1
    lda OBJ_KIND,y
    cmp #$0C
    beq IsCopiedSlot161F_at0
    cmp #$12
    beq IsCopiedSlot161F_at0
IsCopiedSlot161F_at1:
    lda #$00
    rts
IsCopiedSlot161F_at0:
    lda #$01
    rts

; @original Frame39_161F 71:D403
; WHAT IT DOES: Sets frame $39 (Stage 0E's overlay).
; HOW: A store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
Frame39_161F:
.a8
.i8
    lda #$39
    sta OBJ_FRAME,x
    rts

; @original SwingAngleBySine161F 71:D49A
; WHAT IT DOES: Counts OBJ_WORK_E up and sets the angle OBJ_WORK_K to $40 plus $1E times the sine of it (rounded),
; points the speed $0F00 along that angle and runs into FrameByAngle161F (Stage 0E's overlay).
; HOW: An add, ScaleBySine, bit 7 of the product's middle byte as the rounding carry, SetVelocityFromAngle.
; 16-bit: the speed $1E00/$0F00 are 16-bit stores; the rounding of the product's middle byte is a 16-bit add of $80 to zProduct1-2 (the carry of the original's ASL of the low byte); OBJ_WORK_P/E counter stays bytes (separate arrays).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SwingAngleBySine161F:
.a8
.i8
    rep #$20
    .a16
    lda #$1E00
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_P,x
    clc
    adc #$00
    sta OBJ_WORK_P,x
    lda #$01
    adc OBJ_WORK_E,x
    sta OBJ_WORK_E,x
    CALL VecScaleBySine
    rep #$20
    .a16
    lda #$0F00
    sta <zTemp00
    lda <SpriteFlipMask
    clc
    adc #$0080
    xba
    sep #$20
    .a8
    clc
    adc #$40
    sta OBJ_WORK_K,x
    CALL VecSetVelocityFromAngle

; @original FrameByAngle161F 71:D4C7
; WHAT IT DOES: Sets the frame to $3A plus (OBJ_WORK_K less $1C) over 8 (Stage 0E's overlay).
; HOW: An add, three LSR, an add.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FrameByAngle161F:
.a8
.i8
    lda OBJ_WORK_K,x
    clc
    adc #$E4
    lsr a
    lsr a
    lsr a
    clc
    adc #$3A
    sta OBJ_FRAME,x
    rts

; @original FollowChainLink161F 71:D4D7
; WHAT IT DOES: With OBJ_WORK_D 0 runs SwingAngleBySine161F. Otherwise takes the speed and OBJ_WORK_K that slot
; OBJ_WORK_F had a frame before (kept in OBJ_WORK_L-O and OBJ_WORK_I), puts itself at that slot's place and moves
; by that speed; with OBJ_WORK_D 1 sets its frame by the angle (FrameByAngle161F); with 2 takes its X move as its X
; speed and is a block $17 wide the player can stand on, its height $16 plus a table by the X distance, pushing the
; player along X by that move; with 3 or more does nothing more (Stage 0E's overlay).
; HOW: Copies and a swap through the stack, CopyObjectPlace and SXY, ApplyVelocity; 16-bit subtract of the saved X,
; DistanceXToPlayer less 6 clamped to 0 to $F, ContactWithPlayer's carry, zPlayerPush bits 0 and 4, zPushXLo-Hi.
; 16-bit: the speed words VX, VY are copied/swapped as 16-bit words, the OBJ_WORK_L-O holders are written byte by byte from the A word (separate arrays), zPushXLo-Hi is one 16-bit store; the fixed-point X difference (OBJ_X_FRAC, OBJ_X low byte, OBJ_WORK_G/H) stays byte ops.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FollowChainLink161F:
.a8
.i8
    lda OBJ_WORK_D,x
    beq SwingAngleBySine161F
    LDWX OBJ_X, 0
    sta OBJ_WORK_H,x
    lda OBJ_X_FRAC,x
    sta OBJ_WORK_G,x
    ldy OBJ_WORK_F,x
    lda OBJ_WORK_K,y
    sta OBJ_WORK_K,x
    phx
    tya
    asl a
    tay
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VX,y
    sta OBJ_VX,x
    lda OBJ_VY,y
    sta OBJ_VY,x
    sep #$20
    .a8
    ply
    lda OBJ_WORK_O,y
    xba
    lda OBJ_WORK_N,y
    rep #$20
    .a16
    pha
    sep #$20
    .a8
    lda OBJ_WORK_M,y
    xba
    lda OBJ_WORK_L,y
    rep #$20
    .a16
    pha
    lda OBJ_VX,x
    sep #$20
    .a8
    sta OBJ_WORK_L,y
    xba
    sta OBJ_WORK_M,y
    rep #$20
    .a16
    lda OBJ_VY,x
    sep #$20
    .a8
    sta OBJ_WORK_N,y
    xba
    sta OBJ_WORK_O,y
    lda OBJ_WORK_I,y
    pha
    lda OBJ_WORK_K,y
    sta OBJ_WORK_I,y
    pla
    sta OBJ_WORK_K,y
    rep #$20
    .a16
    pla
    sta OBJ_VX,x
    pla
    sta OBJ_VY,x
    sep #$20
    .a8
    tyx
    txa
    tay
    lda OBJ_WORK_F,x
    tax
    CALL VecCopyObjectPlace
    SXY_KEEP
    CALL VecApplyVelocity
    lda OBJ_WORK_D,x
    cmp #$02
    beq FollowChainLink161F_at0
    bcs FollowChainLink161F_at1
    jmp FrameByAngle161F
FollowChainLink161F_at0:
    lda OBJ_X_FRAC,x
    sec
    sbc OBJ_WORK_G,x
    STWX OBJ_VX, 0
    LDWX OBJ_X, 0
    sbc OBJ_WORK_H,x
    STWX OBJ_VX, 1
    CALL VecDistanceXToPlayer
    sec
    sbc #$06
    bcc FollowChainLink161F_at2
    cmp #$10
    bcc FollowChainLink161F_at3
    lda #$0F
    bra FollowChainLink161F_at3
FollowChainLink161F_at2:
    lda #$00
FollowChainLink161F_at3:
    tay
    lda FollowChainLink161FHeights,y
    clc
    adc #$16
    sta <zTemp09
    lda #$17
    sta <zTemp08
    CALL ContactWithPlayer
    bcc FollowChainLink161F_at1
    lda <zPlayerPush
    ora #$11
    sta <zPlayerPush
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    sta <zPushXLo
    sep #$20
    .a8
    rts
FollowChainLink161F_at1:
    rts

; @original SetField8CFromArg161F 71:D650
; WHAT IT DOES: Unless zField8C is negative: steps the state on with OBJ_WORK_D 4, with ProgressCharacter's bit 3
; set makes OBJ_START_ARG's top four bits $C, and sets zField8C to OBJ_START_ARG plus 1 (Stage 0E's overlay).
; HOW: A sign test, INC, stores, an AND and ORA, INC.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SetField8CFromArg161F:
.a8
.i8
    lda <zField8C
    bmi SetField8CFromArg161F_at0
    inc OBJ_STATE,x
    lda #$04
    sta OBJ_WORK_D,x
    lda ProgressCharacter
    and #$08
    beq SetField8CFromArg161F_at1
    lda OBJ_START_ARG,x
    and #$0F
    ora #$C0
    sta OBJ_START_ARG,x
SetField8CFromArg161F_at1:
    lda OBJ_START_ARG,x
    inc a
    sta <zField8C
SetField8CFromArg161F_at0:
    rts

; @original StartFrameByArg161F 71:D6B4
; WHAT IT DOES: In state 0 starts the object with frame OBJ_START_ARG and sprite set 6; in any other state does
; nothing (Stage 0E's overlay).
; HOW: LoadObjectRecord and stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartFrameByArg161F:
.a8
.i8
    lda OBJ_STATE,x
    bne StartFrameByArg161F_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
StartFrameByArg161F_at0:
    rts

