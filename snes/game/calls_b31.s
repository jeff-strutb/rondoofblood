; Object calls, calls_b31: asm/rondo/object/calls_b31.s converted for the SA-1 (8 routines).
.p816
.include "state.inc"
.include "huc.inc"
.export StepThenCarry0EC0, StepThenCarry0EC0StepDD30, OrbitUntilLanding101E, StartSixDrifting1020, OpenVerticalShaft10CD, StopOffscreenThenTurn117C
.export PaceTowardUnlessLeader13FB, SpitNumbered161C

.segment "CODE"
.a8
.i8


; @original StepThenCarry0EC0 71:DC36
; WHAT IT DOES: Runs the platform's steps; unless OBJ_WORK_E counts, then carries the player (PlatformCarry0EC0).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
StepThenCarry0EC0:
    .a8
    .i8
    jsr StepThenCarry0EC0StepDD30
    lda #$BC
    CALL FloatToLine0EC0
    CALL StepOffThenWake0EC0
    lda OBJ_WORK_E,x
    bne @s1
    JUMP PlatformCarry0EC0
@s1:
    dec OBJ_WORK_E,x
    rts

; @original StepThenCarry0EC0StepDD30 71:DD30
; WHAT IT DOES: Moves the object against the scroll of the band OBJ_ANIMATION_AT names (the band's step in X and Y, three bytes each; Stage 09's overlay).
; HOW: Decoded from the disc: the instructions of the original, one for one. 16-bit: for each axis the band's scroll less its background scroll (word subtract, the fraction's borrow carried in; its low byte, sign extended to 16 bits, is the step) and the position less that step (one word subtract, the slot doubled in Y; X pushed and pulled); the fractions stay byte arithmetic. The original's Y axis restarts the carry (SEC) before the position, kept. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last instruction left them.
StepThenCarry0EC0StepDD30:
    .a8
    .i8
    lda OBJ_ANIMATION_AT,x
    and #$7F
    asl a
    phx                         ; the slot kept; X the band doubled for the words
    tax
    lsr a
    tay                         ; Y the band for the byte arrays
    lda ScrollXFrac,y
    sec
    sbc ScrollBandFirst,y
    sta <zTemp00                ; the step's fraction; C the chain's carry
    rep #$20
    .a16
    lda ScrollX,x
    sbc ScrollBgx,x             ; the integer part is the difference's low byte, sign extended
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    sta <zTemp01
    sep #$20
    .a8
    plx
    txa
    asl a
    tay                         ; Y the slot doubled
    lda OBJ_X_FRAC,x
    sec
    sbc <zTemp00
    sta OBJ_X_FRAC,x
    rep #$20
    .a16
    lda OBJ_X,y
    sbc <zTemp01
    sta OBJ_X,y
    sep #$20
    .a8
    lda OBJ_ANIMATION_AT,x
    and #$7F
    asl a
    phx
    tax
    lsr a
    tay
    lda ScrollYFrac,y
    sec
    sbc ScrollBandFourth,y
    sta ScrollBandYFracStep,y
    sta <zTemp00
    rep #$20
    .a16
    lda ScrollY,x
    sbc ScrollBgy,x
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    sta <zTemp01
    sep #$20
    .a8
    plx
    txa
    asl a
    tay
    lda OBJ_Y_FRAC,x
    sec
    sbc <zTemp00
    sta OBJ_Y_FRAC,x
    rep #$20
    .a16
    sec                         ; the original's SEC between the fraction and the position
    lda OBJ_Y,y
    sbc <zTemp01
    sta OBJ_Y,y
    sep #$20
    .a8
    rts

; @original OrbitUntilLanding101E 71:CCF5
; WHAT IT DOES: Turns toward slot $10's angle and flies round it, probing for ground at the bottom (sound $19); until $10 stops, then two states back.
; HOW: The calls in turn. 16-bit: the speed word zTemp00-01 (low byte 0, high byte OBJ_WORK_I) is one word store. No other word.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 10
; @disc bytes OrbitUntilLanding101ETurns 71:CD51 2
OrbitUntilLanding101E:
    .a8
    .i8
    CALL FollowPreviousWithSlot16_101E
    lda OBJ_WORK_E,x
    and #$F8
    cmp OBJ_WORK_D+$10
    bne @at0
    lda OBJ_WORK_D,x
    cmp #$0E
    bne @at1
    lda OBJ_WORK_J,x
    bne @at1
    inc OBJ_WORK_J,x
    lda #$00
    sta <zProduct1
    lda #$03
    CALL VecProbeTerrain
    and #$03
    beq @at1
    lda #$19
    CALL VecSoundCommand
    CALL StartSix9A_101E
    bra @at1
@at0:
    ldy OBJ_FACING_LEFT+$10
    lda OBJ_WORK_E,x
    clc
    adc OrbitUntilLanding101ETurns,y
    sta OBJ_WORK_E,x
@at1:
    rep #$20
    .a16
    lda OBJ_WORK_I,x
    and #$00FF
    xba
    sta <zTemp00                ; the speed word: low byte 0, high byte OBJ_WORK_I
    sep #$20
    .a8
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_M+$10
    bne @at2
    dec OBJ_STATE,x
    dec OBJ_STATE,x
@at2:
    rts

; @original StartSixDrifting1020 71:D990
; WHAT IT DOES: Starts eight kind $B1 pieces in the eight slots from this one, placed by a table and the scroll, then runs the first.
; HOW: The calls in turn. 16-bit: each piece's OBJ_X is one word copy from the places table (the slot doubled in X, X pushed and pulled). The height's low byte and the scroll offset added to the position's low byte alone are byte accesses, as in the original.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes StartSixDrifting1020Places 71:D9D2 24
StartSixDrifting1020:
    .a8
    .i8
    lda OBJ_START_ARG,x
    sta <zTemp00
    ldy #$0E
    txa
    clc
    adc #$07
    tax
@at0:
    CALL VecClearObject
    lda #$B1
    sta OBJ_KIND,x
    lda <zTemp00
    sta OBJ_START_ARG,x
    phx
    txa
    asl a
    tax
    lda #$80
    sta OBJ_Y,x                 ; the low byte alone (byte data)
    rep #$20
    .a16
    lda StartSixDrifting1020Places,y
    sta OBJ_X,x
    sep #$20
    .a8
    lda ScrollX+0
    and #$0F
    eor #$FF
    inc a
    clc
    adc OBJ_X,x                 ; added to the low byte alone, no carry on (byte data)
    sta OBJ_X,x
    plx
    dex
    dey
    dey
    bpl @at0
    inx
    JUMP DriftingBackground1020

; @original OpenVerticalShaft10CD 71:C358
; WHAT IT DOES: Pushes the player up until the scroll reaches the top; then the level turns horizontal with its object stream at $B229.
; HOW: The calls in turn. 16-bit: the stream position (LevelStreamLo-Hi) is one word store. ScrollY's low byte alone is tested and the scroll limits' high bytes set alone: byte accesses.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
OpenVerticalShaft10CD:
    .a8
    .i8
    lda ScrollY+0
    beq @at0
    lda #$FF
    sta <zPushYHi
    lda #$09
    sta <zPlayerPush
    rts
@at0:
    stz ScrollYFrac
    lda #$01
    sta OBJ_WORK_E
    lda #$0C
    sta CameraMode
    lda #$1C
    sta <zRasterEffect
    lda #$01
    sta ScrollXMinHi
    lda #$06
    sta ScrollXMaxHi
    lda #$00
    sta LevelAxis
    rep #$20
    .a16
    lda #$B229
    sta LevelStreamLo           ; the stream's position, low and high together
    sep #$20
    .a8
    SMB_KEEP 4, <zField8E
    lda #$FE
    CALL VecSoundCommand
    CALL VecRecordObjectEvent
    JUMP VecClearObject

; @original StopOffscreenThenTurn117C 70:BBEB
; WHAT IT DOES: Stops (gone if far off screen), then after $20 counts faces the player and goes on; then $BC50.
; HOW: The calls in turn. 16-bit: OBJ_VX cleared by one word store and the list pointer by one word store (the slot doubled in Y). The position's high byte (0, or its sign) and low byte (against $40, $C0) are tested one at a time, as the original does: byte accesses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 11
; @disc bytes Frames117C_447 70:BC47 10
StopOffscreenThenTurn117C:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
    .a8
    lda #$20
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
    lda OBJ_X+1,y               ; the high byte alone: 0, or its sign (byte data)
    beq @at1
    bmi @at2
    lda OBJ_X,y
    cmp #$40
    bcc @at3
    JUMP VecClearObject
@at3:
    rts
@at2:
    lda OBJ_X,y
    cmp #$C0
    bcs @at1
    JUMP VecClearObject
@at1:
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(Frames117C_447)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @at4
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at4:
    JUMP ToState3WhenOffFloor117C

; @original PaceTowardUnlessLeader13FB 70:B4D9
; WHAT IT DOES: Nearer than $60 (or at the far limit, turned round) walks; unless slot $11 is in state 3, after $40 counts state 4.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
PaceTowardUnlessLeader13FB:
    .a8
    .i8
    lda #$01
    sta OBJ_WORK_L,x
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_J,x
    CALL VecDistanceXToPlayer
    cmp #$FF
    bcs @at0
    cmp #$60
    bcs @at1
    bra @at2
@at0:
    lda OBJ_WORK_J,x
    eor #$01
    sta OBJ_WORK_J,x
@at2:
    CALL WalkByTable13FB
@at1:
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda OBJ_STATE+$11
    cmp #$03
    beq @at3
    lda OBJ_WORK_G,x
    bne @at4
    stz OBJ_WORK_L,x
    lda #$40
    sta OBJ_WORK_G,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at4:
    dec OBJ_WORK_G,x
@at3:
    rts

; @original SpitNumbered161C 70:BD5B
; WHAT IT DOES: While the list runs, every fourth count spits a numbered kind $49 object; at its end state 5.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 14
; @disc bytes Frames161C_59E 70:BD9E 28
SpitNumbered161C:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames161C_59E)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    lda OBJ_WORK_H,x
    and #$03
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$11
    CALL VecSoundCommand
    lda #$49
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_I,x
    and #$07
    sta OBJ_WORK_D,y
    inc OBJ_WORK_I,x
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    rts
@at0:
    lda #$20
    sta OBJ_WORK_D,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts
