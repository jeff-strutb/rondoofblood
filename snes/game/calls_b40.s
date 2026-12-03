; Object calls, calls_b40: asm/rondo/object/calls_b40.s converted for the SA-1 (30 routines).
.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.export ScatterFromWork088D, RideWaterThrowing09EB, AimUpUntilTop0CAC, LoadRandomFall0E0C, FallUntilFloor0E0C, HomeForAWhile101D
.export FallShedByArg101D, SpillThenEnd101F, LoadArcBySlot10CD, HomeArc10CD, LoadCarrier117B, RunCarrier117B
.export WalkByList117D, DropOnFrame117D, ThrowAndRise117D, HomeBobbing117F, ThrowWhileCounting12DB, LoadSplash12DB
.export ListSink12DB, RiseThenAim12DB, ScatterFromSlot16_12DD, SlowingFlight12DD, LoadScatter13FC, ListMoveY13FC
.export LoadShard161C, FallShedding161C, LoadByArgTables16CC, SpawnFallThenWait16CC, LoadWaver18DC, Waver18DC

.segment "CODE"
.a8
.i8

; WLDX/WLDY: A := byte `off` (0 low, 1 high) of the word `field` of the slot in X (Y): the index is doubled
; for the word array and put back; X, Y, C, V, D and I kept, N and Z from the byte.
.macro WLDX field, off
    php
    phx
    txa
    asl a
    tax
    lda field+off,x
    plx
    plp
    ora #$00
.endmacro

; WSTX/WSTY, WSTZX/WSTZY: store A (or zero) to that byte of the slot's word; A, X, Y and every flag kept.
.macro WSTX field, off
    php
    phx
    pha
    txa
    asl a
    tax
    pla
    sta field+off,x
    plx
    plp
.endmacro

.macro WSTY field, off
    php
    phy
    pha
    tya
    asl a
    tay
    pla
    sta field+off,y
    ply
    plp
.endmacro

.macro WSTZX field, off
    php
    phx
    pha
    txa
    asl a
    tax
    pla
    stz field+off,x
    plx
    plp
.endmacro

; @original ScatterFromWork088D 71:C18D
; WHAT IT DOES: Takes the place of the object in OBJ_WORK_D, steps at random, then random speeds; state on.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 31 33
; @disc bytes ScatterFromWork088DSpeedsX 71:C1E7 25
; @disc bytes ScatterFromWork088DSpeedsY 71:C1EF 17
ScatterFromWork088D:
    .a8
    .i8
    ldy OBJ_WORK_D,x
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    WSTX OBJ_VX, 1
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$18
    WSTX OBJ_VY, 1
    CALL VecApplyVelocity
    CALL VecNextRandom
    and #$03
    inc a
    sta OBJ_WORK_E,x
    CALL VecNextRandom
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda ScatterFromWork088DSpeedsX,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecNextRandom
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda ScatterFromWork088DSpeedsY,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    rts

; @original RideWaterThrowing09EB 70:B465
; WHAT IT DOES: Rides the water, pushing no more, throwing and spawning; below the screen starts kind $31 in slot $11 and goes.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 37 39
; @disc bytes Frames09EB_31C 70:B31C 16
RideWaterThrowing09EB:
    .a8
    .i8
    lda #$8D
    sta OBJ_SPRITE_ATTR,x
    rep #$20
    .a16
    lda #.loword(Frames09EB_31C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$20
    sta <zTemp08
    lda #$2C
    sta <zTemp09
    CALL ContactWithPlayer
    lda <zPlayerPush
    and #$F9
    sta <zPlayerPush
    CALL PickWaterLevel
    CALL ThrowOnCounts09EB
    CALL SpawnEveryFew09EB_3C4
    CALL VecApplyVelocityY
    WLDX OBJ_Y, 1
    beq @at0
    ldy #$11
    CALL VecClearObjectInY
    lda #$31
    CALL VecStartObjectAtPlace
    stz LevelYHi
    stz RasterWaterWanted
    CALL VecClearObject
@at0:
    rts

; @original AimUpUntilTop0CAC 70:B99C
; WHAT IT DOES: Flies up above the player; at the top stops with sound $BE and substate on.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); routines of other files by CALL/JUMP. The point zTemp08-0B and the speed zTemp00-01 are word stores (OBJ_X copied by one 16-bit load and store); OBJ_VX and OBJ_VY zeroed by 16-bit stores.
; Entry: X object. Exit: no caller reads a register after it.
AimUpUntilTop0CAC:
    .a8
    .i8
    rep #$20
    .a16
    lda OBJ_X
    sta <zTemp08
    lda #$0020
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    pha
    rep #$20
    .a16
    lda #$0300
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    WLDX OBJ_Y, 0
    cmp #$28
    bcs @at0
    lda #$BE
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
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LoadRandomFall0E0C 70:BB81
; WHAT IT DOES: Loads above the screen with a random X speed, frame and box.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc load scene 5 0 55 57
; @disc bytes LoadRandomFall0E0CLooks 70:BBC0 40
; @disc bytes LoadRandomFall0E0CSpeeds 70:BBC8 32
LoadRandomFall0E0C:
    .a8
    .i8
    lda OBJ_STATE,x
    bne FallUntilFloor0E0C
    CALL VecLoadObjectRecord
    WSTZX OBJ_X, 1
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FFF0
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    CALL VecNextRandom
    and #$0F
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadRandomFall0E0CSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecNextRandom
    and #$03
    asl a
    tay
    lda LoadRandomFall0E0CLooks,y
    sta OBJ_FRAME,x
    lda LoadRandomFall0E0CLooks+1,y
    sta OBJ_HITBOX_HALF_W,x
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original FallUntilFloor0E0C 70:BBE8
; WHAT IT DOES: Falls; on the floor becomes kind $9B.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
FallUntilFloor0E0C:
    .a8
    .i8
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VY,x
    clc
    adc #$0020
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocity
    lda #$06
    sta <zProduct1
    lda #$09
    CALL VecProbeTerrain
    and #$01
    beq @at0
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
@at0:
    rts

; @original HomeForAWhile101D 71:C18F
; WHAT IT DOES: Heads for a point beside the player, speeding up, for 96 frames, then the state back.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit runs (rep #$20 / sep #$20): zTemp08.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 10
; @disc bytes HomeForAWhile101DOffsets 71:C203 4
HomeForAWhile101D:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    bne @at0
    CALL VecAngleToPlayer
    sta OBJ_WORK_D,x
    lda #$01
    sta OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    lda #$60
    sta OBJ_WORK_J,x
    inc OBJ_SUBSTATE,x
    rts
@at0:
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_START_ARG,x
    and #$01
    asl a
    tay
    rep #$20
    .a16
    lda HomeForAWhile101DOffsets,y
    sta <zTemp08
    sep #$20
    .a8
    lda #$10
    sta <zTemp0A
    stz <zTemp0B
    CALL VecAngleToPlayerOffset
    sta <zTemp02
    lda #$01
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    clc
    adc #$06
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    adc #$00
    sta OBJ_WORK_E,x
    dec OBJ_WORK_J,x
    bne @at1
    dec OBJ_STATE,x
@at1:
    rts

; @original FallShedByArg101D 71:C207
; WHAT IT DOES: Falls (or rises with OBJ_WORK_N) shedding pieces by argument; off screen it is cleared.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
FallShedByArg101D:
    .a8
    .i8
    lda OBJ_SPRITE_ATTR,x
    ora #$10
    sta OBJ_SPRITE_ATTR,x
    WLDX OBJ_Y, 1
    beq @at0
    lda OBJ_START_ARG,x
    bne @at1
    lda #$06
    sta ScrollXMaxHi
@at1:
    JUMP VecClearObject
@at0:
    lda OBJ_WORK_N,x
    beq @lb3
    brl @at2
@lb3:
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VY,x
    clc
    adc #$0020
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocityY
    lda <zWaveCounter
    and #$03
    sta <zTemp00
    lda OBJ_START_ARG,x
    and #$03
    cmp <zTemp00
    bne @at3
    CALL VecFindFreeSlotFrom30
    bcc @at3
    lda OBJ_START_ARG,x
    beq @at4
    lda #$9B
    CALL VecStartObjectAtPlace
    bra @at5
@at4:
    lda #$9C
    CALL VecStartObjectAtPlace
@at5:
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$08
    WSTY OBJ_VX, 1
    SXY_KEEP
    CALL VecApplyVelocityX
    SXY_KEEP
@at3:
    rts
@at2:
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VY,x
    sec
    sbc #$0020
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocityY
    rts

; @original SpillThenEnd101F 71:D6AD
; WHAT IT DOES: Spills kind $9B pieces until OBJ_WORK_D runs out; then a script, the event recorded, the doors released.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
SpillThenEnd101F:
    .a8
    .i8
    dec OBJ_WORK_D,x
    beq @at0
    TST_KEEP $07, <zWaveCounter
    bne @at1
    lda #$15
    CALL VecSoundCommand
@at1:
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$9B
    CALL VecStartObjectAtPlace
    CALL VecNextRandom
    and #$3F
    sec
    sbc #$20
    WSTY OBJ_VY, 1
    CALL VecNextRandom
    and #$0F
    clc
    adc #$E8
    WSTY OBJ_VX, 1
    SXY_KEEP
    CALL VecApplyVelocityY
    CALL VecApplyVelocityX
    SXY_KEEP
@at2:
    rts
@at0:
    phx
    lda #$81
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    CALL VecRecordObjectEvent
    stz StageDoorHeld
    JUMP VecClearObject

; @original LoadArcBySlot10CD 71:C23E
; WHAT IT DOES: Loads a first step and heading by slot; speed 3.0.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 67 69
; @disc bytes LoadArcBySlot10CDArcs 71:C275 24
LoadArcBySlot10CD:
    .a8
    .i8
    lda OBJ_STATE,x
    bne HomeArc10CD
    CALL VecLoadObjectRecord
    txa
    sec
    sbc #$13
    asl a
    asl a
    tay
    lda LoadArcBySlot10CDArcs,y
    WSTX OBJ_VX, 1
    lda LoadArcBySlot10CDArcs+1,y
    WSTX OBJ_VY, 1
    lda LoadArcBySlot10CDArcs+2,y
    sta OBJ_WORK_D,x
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    CALL VecApplyVelocity
    lda #$03
    sta OBJ_WORK_E,x
    lda #$00
    sta OBJ_WORK_F,x
    rts

; @original HomeArc10CD 71:C28D
; WHAT IT DOES: Flies on its heading turning to the player, speeding up to 3.75 while on target, else slowing to 0.5.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames10CD_314 71:C314 6
HomeArc10CD:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames10CD_314)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    CALL VecAngleToPlayer
    sta <zTemp02
    lda #$04
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FC
    sta OBJ_WORK_D,x
    sec
    sbc <zTemp02
    clc
    adc #$08
    cmp #$10
    bcs @at0
    lda OBJ_WORK_E,x
    cmp #$03
    bcc @at1
    lda OBJ_WORK_F,x
    cmp #$C0
    bcc @at1
    lda #$03
    sta OBJ_WORK_E,x
    lda #$C0
    sta OBJ_WORK_F,x
    rts
@at1:
    lda OBJ_WORK_F,x
    clc
    adc #$10
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    adc #$00
    sta OBJ_WORK_E,x
@at3:
    rts
@at0:
    lda OBJ_WORK_E,x
    bne @at2
    lda OBJ_WORK_F,x
    cmp #$50
    bcc @at3
@at2:
    lda OBJ_WORK_F,x
    sec
    sbc #$10
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    sbc #$00
    sta OBJ_WORK_E,x
    rts

; @original LoadCarrier117B 70:B0D2
; WHAT IT DOES: Rises to the line; once loaded keeps its level place and range by argument.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. OBJ_X plus the scroll (screen byte over ScrollX's low byte) is one 16-bit add; its low and high bytes go to OBJ_WORK_K and OBJ_WORK_J (XBA for the high); OBJ_VX is a 16-bit constant store.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 11
; @disc bytes LoadCarrier117BRanges 70:B112 32
LoadCarrier117B:
    .a8
    .i8
    CALL RiseToLine117B
    lda OBJ_STATE,x
    bne RunCarrier117B
    CALL VecLoadObjectRecord
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FF60
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX+0               ; A the screen byte over the scroll's low byte
    rep #$20
    .a16
    clc
    adc OBJ_X,y
    sep #$20
    .a8
    sta OBJ_WORK_K,x            ; the sum's low byte
    xba
    sta OBJ_WORK_J,x            ; its high byte
    WLDX OBJ_Y, 0
    sta OBJ_WORK_E,x
    lda OBJ_START_ARG,x
    asl a
    tay
    lda LoadCarrier117BRanges,y
    sta OBJ_WORK_H,x
    lda LoadCarrier117BRanges+1,y
    sta OBJ_WORK_G,x
    rts

; @original RunCarrier117B 70:B132
; WHAT IT DOES: The carrier's frame, with a second step when far off screen.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
RunCarrier117B:
    .a8
    .i8
    CALL PlaceAtLevelWhenCount117B
    CALL CarrierPlatform117B
    CALL SpeedXTowardTarget117B
    CALL PaceBackAndForth117B
    CALL FarOffScreenX117B
    bcc @at0
    CALL SpeedXTowardTarget117B
    CALL PaceBackAndForth117B
@at0:
    rts

; @original WalkByList117D 71:C097
; WHAT IT DOES: Plays the list at $C0D1; on its steps walks by OBJ_WORK_E and probes ahead; at its end state 3.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes WalkByList117DSpeeds 71:C0CF 21
; @disc bytes Frames117D_0D1 71:C0D1 20
WalkByList117D:
    .a8
    .i8
    stz OBJ_WORK_I,x
    rep #$20
    .a16
    lda #.loword(Frames117D_0D1)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$2D
    bne @at2
    lda #$46
    CALL VecSoundCommand
@at2:
    ldy OBJ_WORK_E,x
    lda WalkByList117DSpeeds,y
    WSTX OBJ_VX, 1
    CALL ProbeHeight12Tail117C
    bcs DropOnFrame117D
    rts
@at0:
    lda #$01
    sta OBJ_WORK_I,x
    lda #$03
    sta OBJ_STATE,x
@at1:
    rts

; @original DropOnFrame117D 71:C0E4
; WHAT IT DOES: From frame $2D starts a kind $2E piece with the facing and frame.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
DropOnFrame117D:
    .a8
    .i8
    lda OBJ_FRAME,x
    cmp #$2D
    bcc @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$2E
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda OBJ_FRAME,x
    sta OBJ_WORK_D,y
@at0:
    rts

; @original ThrowAndRise117D 71:C742
; WHAT IT DOES: Throws on its counts and hops higher step by step on frame $5C; cleared after OBJ_WORK_D frames.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes ThrowAndRise117DHops 71:C782 23
; @disc bytes Frames117D_790 71:C790 10
ThrowAndRise117D:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames117D_790)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_D,x
    bne @at0
    JUMP VecClearObject
@at0:
    CALL ThrowOnCounts117D
    lda #$06
    CALL VecStopOnLanding
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$5C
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
    lda ThrowAndRise117DHops,y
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

; @original HomeBobbing117F 71:D0CF
; WHAT IT DOES: Heads for the point 32 above the player with a speed that swells and falls.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames117F_128 71:D128 10
HomeBobbing117F:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames117F_128)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    rep #$20
    .a16
    stz <zTemp08
    sep #$20
    .a8
    lda #$E0
    sta <zTemp0A
    lda #$FF
    sta <zTemp0B
    CALL VecAngleToPlayerOffset
    sta <zTemp02
    lda #$01
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    lda #$C0
    sta <zTemp00
    lda #$00
    sta <zTemp01
    lda OBJ_WORK_H,x
    CALL VecScaleByCosine
    lda OBJ_WORK_H,x
    clc
    adc #$02
    sta OBJ_WORK_H,x
    lda <zProduct1
    clc
    adc #$40
    sta <zTemp00
    lda <zProduct2
    adc #$01
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts

; @original ThrowWhileCounting12DB 70:B33C
; WHAT IT DOES: Throws kind $9E pieces on its counts; at the end draws tile script 7 and is cleared.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 12
; @disc bytes ThrowWhileCounting12DBCounts 70:B387 24
; @disc bytes ThrowWhileCounting12DBSpeeds 70:B38F 16
ThrowWhileCounting12DB:
    .a8
    .i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$07
    CLY_KEEP
    CALL VecDrawTileScript
    CALL VecClearObject
    rts
@at0:
    CLY_KEEP
@at2:
    lda OBJ_WORK_E,x
    and #$3F
    cmp ThrowWhileCounting12DBCounts,y
    beq @at1
    iny
    cpy #$08
    bcc @at2
    rts
@at1:
    stx <zRichterObject
    sty <zHitSlot
    CALL VecFindFreeSlotFrom30
    bcc @at3
    lda #$9E
    CALL VecStartObjectAtPlace
    lda #$15
    CALL VecSoundCommand
    lda <zHitSlot
    asl a
    tax
    lda ThrowWhileCounting12DBSpeeds,x
    WSTY OBJ_VX, 1
    lda ThrowWhileCounting12DBSpeeds+1,x
    WSTY OBJ_VY, 1
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zRichterObject
@at3:
    rts

; @original LoadSplash12DB 70:B39F
; WHAT IT DOES: Loads, scatters a random first step, then takes random speeds.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes LoadSplash12DBSpeedsX 70:B3ED 16
; @disc bytes LoadSplash12DBSpeedsY 70:B3F5 8
LoadSplash12DB:
    .a8
    .i8
    lda OBJ_STATE,x
    beq @lb2
    brl ListSink12DB
@lb2:
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$18
    WSTX OBJ_VX, 1
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$20
    WSTX OBJ_VY, 1
    CALL VecApplyVelocity
    CALL VecNextRandom
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadSplash12DBSpeedsX,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecNextRandom
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadSplash12DBSpeedsY,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts

; @original ListSink12DB 70:B3FD
; WHAT IT DOES: Plays the list at $B411 moving along Y; cleared at its end.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames12DB_411 70:B411 8
ListSink12DB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames12DB_411)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    CALL VecApplyVelocityY
    rts

; @original RiseThenAim12DB 70:B5F4
; WHAT IT DOES: Rises speeding up; at the top aims at point (slot 0's X, 120) and substate on.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. OBJ_VY -= $18 is one 16-bit subtract; the point zTemp08-0B and the speed zTemp00-01 are word stores.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames12DB_682 70:B682 6
RiseThenAim12DB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames12DB_682)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VY,x
    sec
    sbc #$0018
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    WLDX OBJ_Y, 1
    bne @at0
    WLDX OBJ_Y, 0
    cmp #$30
    bcs @at1
@at0:
    rep #$20
    .a16
    lda OBJ_X
    sta <zTemp08
    lda #$0078
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    pha
    rep #$20
    .a16
    lda #$0300
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original ScatterFromSlot16_12DD 71:C20F
; WHAT IT DOES: Placed ahead of slot $10; once loaded takes a random heading and speed by its facing.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes ScatterFromSlot16_12DDSteps 71:C255 4
; @disc bytes ScatterFromSlot16_12DDHeadings 71:C257 2
ScatterFromSlot16_12DD:
    .a8
    .i8
    ldy #$10
    CALL VecCopyObjectPlaceBack
    ldy OBJ_FACING_LEFT+16
    lda ScatterFromSlot16_12DDSteps,y
    WSTX OBJ_VX, 1
    lda #$E8
    WSTX OBJ_VY, 1
    CALL VecApplyVelocity
    lda OBJ_STATE,x
    bne SlowingFlight12DD
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT+16
    CALL VecNextRandom
    and #$7F
    clc
    adc ScatterFromSlot16_12DDHeadings,y
    sta OBJ_WORK_D,x
    CALL VecNextRandom
    and #$1F
    clc
    adc #$08
    sta OBJ_WORK_E,x
    sta <zTemp01
    stz <zTemp00
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts

; @original SlowingFlight12DD 71:C259
; WHAT IT DOES: Flies on its heading slower each frame; cleared at 0.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames12DD_27D 71:C27D 8
SlowingFlight12DD:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames12DD_27D)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    stz <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    dec OBJ_WORK_E,x
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original LoadScatter13FC 70:B94D
; WHAT IT DOES: Loads and scatters at random, stepping from slot $10 first with an argument.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 76 78
; @disc bytes LoadScatter13FCSteps 70:B99E 10
; @disc bytes LoadScatter13FCSpeeds 70:B9A0 8
LoadScatter13FC:
    .a8
    .i8
    lda OBJ_STATE,x
    beq @lb1
    brl ListMoveY13FC
@lb1:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    beq @at0
    ldy OBJ_FACING_LEFT+16
    lda LoadScatter13FCSteps,y
    WSTX OBJ_VX, 1
    lda #$20
    WSTX OBJ_VY, 1
    CALL VecApplyVelocity
@at0:
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    WSTX OBJ_VX, 1
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$20
    WSTX OBJ_VY, 1
    CALL VecApplyVelocity
    CALL VecNextRandom
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadScatter13FCSpeeds,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts

; @original ListMoveY13FC 70:B9A8
; WHAT IT DOES: Plays the list at $B9BB moving along Y; cleared at its end.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames13FC_1BB 70:B9BB 8
ListMoveY13FC:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames13FC_1BB)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    JUMP VecApplyVelocityY

; @original LoadShard161C 70:BE6E
; WHAT IT DOES: Loads a shard with its frame and speed by argument.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 14
; @disc bytes LoadShard161CSpeeds 70:BEB0 36
LoadShard161C:
    .a8
    .i8
    lda OBJ_STATE,x
    bne FallShedding161C
    CALL VecLoadObjectRecord
    lda #$08
    sta OBJ_SPRITE_SET,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    lda OBJ_START_ARG,x
    clc
    adc #$28
    sta OBJ_FRAME,x
    lda OBJ_START_ARG,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadShard161CSpeeds,y
    sta OBJ_VX,x
    lda LoadShard161CSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original FallShedding161C 70:BED4
; WHAT IT DOES: Falls; at random sheds a kind $9B piece with a speed by argument.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes FallShedding161CSheds 70:BF20 18
FallShedding161C:
    .a8
    .i8
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VY,x
    clc
    adc #$0020
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocity
    CALL VecNextRandom
    and #$07
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$9B
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    phx
    lda OBJ_START_ARG,x
    asl a
    tax
    lda FallShedding161CSheds,x
    WSTY OBJ_VX, 1
    lda FallShedding161CSheds+1,x
    WSTY OBJ_VY, 1
    SXY_KEEP
    lda OBJ_FACING_LEFT,x
    beq @at1
    CALL VecNegateVelocityX
@at1:
    CALL VecApplyVelocity
    SXY_KEEP
    plx
@at0:
    rts

; @original LoadByArgTables16CC 70:BCF5
; WHAT IT DOES: Loads, frame and speed by argument.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc load scene 5 0 82 84
; @disc bytes LoadByArgTables16CCFrames 70:BD2A 30
; @disc bytes LoadByArgTables16CCSpeeds 70:BD30 24
LoadByArgTables16CC:
    .a8
    .i8
    lda OBJ_STATE,x
    bne SpawnFallThenWait16CC
    CALL VecLoadObjectRecord
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    ldy OBJ_START_ARG,x
    lda LoadByArgTables16CCFrames,y
    sta OBJ_FRAME,x
    lda OBJ_START_ARG,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadByArgTables16CCSpeeds,y
    sta OBJ_VX,x
    lda LoadByArgTables16CCSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; @original SpawnFallThenWait16CC 70:BD48
; WHAT IT DOES: With A the state: 1 falls to Y $BC spawning, then waits 64 spawning and is cleared.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
SpawnFallThenWait16CC:
    .a8
    .i8
    dec a
    bne @at0
    CALL SpawnAtRandom16CC
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VY,x
    clc
    adc #$0018
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocity
    WLDX OBJ_Y, 0
    cmp #$BC
    bcc @at1
    lda #$BC
    WSTX OBJ_Y, 0
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at1:
    rts
@at0:
    CALL SpawnAtRandom16CC
    dec OBJ_WORK_D,x
    bne @at2
    JUMP VecClearObject
@at2:
    rts

; @original LoadWaver18DC 70:BC86
; WHAT IT DOES: Loads, steps by facing and takes a heading by slot, facing and how near the player stands.
; HOW: The calls in turn. Words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, zero-page pairs) are 16-bit loads, stores and adds (rep #$20 / sep #$20, the slot doubled); a lone byte of a word stays a byte access (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 16
; @disc bytes LoadWaver18DCSteps 70:BCDA 20
; @disc bytes LoadWaver18DCHeadings 70:BCDC 18
LoadWaver18DC:
    .a8
    .i8
    inc OBJ_WORK_E,x
    lda OBJ_STATE,x
    bne Waver18DC
    CALL VecLoadObjectRecord
    lda #$02
    sta OBJ_WORK_F,x
    lda #$40
    sta OBJ_WORK_G,x
    ldy OBJ_FACING_LEFT,x
    lda LoadWaver18DCSteps,y
    WSTX OBJ_VX, 1
    lda #$20
    WSTX OBJ_VY, 1
    CALL VecApplyVelocity
    txa
    sec
    sbc #$30
    sta <zTemp00
    lda OBJ_FACING_LEFT,x
    asl a
    asl a
    clc
    adc <zTemp00
    sta <zTemp00
    CALL VecDistanceXToPlayer
    cmp #$30
    bcs @at0
    lda OBJ_Y+0
    cmp #$AA
    bne @at0
    lda <zTemp00
    clc
    adc #$08
    sta <zTemp00
@at0:
    ldy <zTemp00
    lda LoadWaver18DCHeadings,y
    sta OBJ_WORK_D,x
    rts

; @original Waver18DC 70:BCEE
; WHAT IT DOES: Flies on its heading speeding up, turning every eighth frame to a heading by facing.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Waver18DCAims 70:BCEC 2
; @disc bytes Frames18DC_53C 70:BD3C 18
Waver18DC:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames18DC_53C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_G,x
    clc
    adc #$08
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    adc #$00
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    and #$07
    bne @at0
    ldy OBJ_FACING_LEFT,x
    lda Waver18DCAims,y
    sta <zTemp02
    lda #$01
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
@at0:
    rts
