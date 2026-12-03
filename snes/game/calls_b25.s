; Object calls, calls_b25: asm/rondo/object/calls_b25.s converted for the SA-1 (13 routines).
.p816
.include "state.inc"
.include "huc.inc"
.export RaiseColumn072C, ShatterEleven0EBD, PlayerRidesBell0EBD, SwoopAndClimb0EBF, SwoopAndClimb0EBFStepD398, SwoopAndClimb0EBFStepD373
.export HoverThenSwoop0EC0, StepOffThenWake0EC0, OrbitSlot1F_101D, SwoopAndClimb117B, ShatterEight117D, SlideWhileList161D
.export BobbingLift161E

.segment "CODE"
.a8
.i8

; @original RaiseColumn072C 70:BBD9
; WHAT IT DOES: After OBJ_WORK_J: placed under slot 0, the parts in slots $11-$26 spread down 16 apart, then launched upward.
; HOW: OBJ_Y = $0140, OBJ_VX = 0 and OBJ_VY = $F680 are 16-bit stores; each part's OBJ_Y gets the running offset zTemp00-01 added as a 16-bit add, and the offset grows by $10 as a 16-bit add (the X register holds the doubled part slot inside the loop and is restored; nothing after reads C or Z).
; Entry: X object. Exit: as the last call, compare or load left them.
RaiseColumn072C:
.a8
.i8
    dec OBJ_WORK_J,x
    beq @lb4
    brl @at0
@lb4:
    lda #$8A
    CALL VecSoundCommand
    ldy #$00
    CALL VecCopyObjectPlaceBack
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0140
    sta OBJ_Y,y
    sep #$20
    .a8
    CALL StartPieceChain
    rep #$20
    .a16
    lda #$0010
    sta <zTemp00
    sep #$20
    .a8
    ldy #$11
    phx
@at1:
    tya
    asl a
    tax
    rep #$20
    .a16
    clc
    lda OBJ_Y,x
    adc <zTemp00
    sta OBJ_Y,x
    clc
    lda <zTemp00
    adc #$0010
    sta <zTemp00
    sep #$20
    .a8
    iny
    cpy #$27
    bcc @at1
    plx
    lda #$02
    sta OBJ_HITBOX_ON,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    lda #$F680
    sta OBJ_VY,y
    sep #$20
    .a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ShatterEleven0EBD 71:C000
; WHAT IT DOES: Clears the neighbouring parts and scatters 11 pieces with their waits and speeds, then becomes kind $9C.
; HOW: Each piece's OBJ_VX and OBJ_VY are 16-bit stores of the table's two big-endian bytes (loaded as a word and swapped with xba); the new slot doubled in Y once per piece.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 9
; @disc bytes ShatterEleven0EBDPieces 71:C065 66
ShatterEleven0EBD:
.a8
.i8
    txa
    tay
    iny
    CALL VecClearObjectInY
    dey
    dey
    CALL VecClearObjectInY
    CLY_KEEP
@at1:
    sty <zBurstCount
    CALL ClearFirstEmptySlot0EBD
    bcc @at0
    lda #$37
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    stx <zClimbStepBefore
    lda <zBurstCount
    asl a
    sta <zTemp00
    asl a
    clc
    adc <zTemp00
    tax
    lda ShatterEleven0EBDPieces,x
    sta OBJ_WORK_D,y
    lda ShatterEleven0EBDPieces+1,x
    sta OBJ_WORK_E,y
    tya
    asl a
    tay
    rep #$20
    .a16
    lda ShatterEleven0EBDPieces+2,x
    xba
    sta OBJ_VX,y
    lda ShatterEleven0EBDPieces+4,x
    xba
    sta OBJ_VY,y
    sep #$20
    .a8
    ldx <zClimbStepBefore
    ldy <zBurstCount
    iny
    cpy #$0B
    bcc @at1
@at0:
    lda #$30
    sta OBJ_WORK_L+$11
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @original PlayerRidesBell0EBD 71:C78F
; WHAT IT DOES: Under it, pressing down: the player is held while its animation rings (sound $3B).
; HOW: OBJ_X and OBJ_Y low bytes are byte data here (a distance and an offset, never carried into the high byte); the slot doubled once in Y. The frame list pointer is one 16-bit store.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc bytes Frames0EBD_780 71:C780 16
PlayerRidesBell0EBD:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    rts
@at0:
    lda OBJ_SUBSTATE,x
    bne @at1
    lda OBJ_STATE
    bne @at2
    txa
    asl a
    tay
    lda OBJ_X+0
    sec
    sbc OBJ_X,y
    clc
    adc #$0C
    cmp #$18
    bcs @at2
    lda <zPadPressed
    and #$10
    beq @at2
    inc OBJ_SUBSTATE,x
    lda OBJ_X+0
    sta OBJ_X,y
    lda OBJ_Y+0
    clc
    adc #$D8
    sta OBJ_Y,y
@at2:
    rts
@at1:
    lda #$C0
    sta OBJ_WORK_E
    lda #$10
    sta OBJ_WORK_F
    rep #$20
    .a16
    lda #.loword(Frames0EBD_780)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at3
    stz OBJ_SUBSTATE,x
    stz OBJ_FRAME,x
    stz OBJ_WORK_E
    rts
@at3:
    bcc @at4
    lda #$3B
    CALL VecSoundCommand
@at4:
    rts

; @original SwoopAndClimb0EBF 71:D308
; WHAT IT DOES: Swoops toward the player: first falling (turning frame while moving the other way), then climbing to Y OBJ_WORK_J.
; HOW: OBJ_VX gets the step added and OBJ_VY gets $10 subtracted as 16-bit operations (C V N as the original; Z and A are loaded over by the next instructions); OBJ_VX's high byte alone is rotated for its sign (byte data).
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc bytes SwoopAndClimb0EBFSteps 71:D36F 4
SwoopAndClimb0EBF:
.a8
.i8
    CALL VecApplyVelocity
    CALL VecSideOfPlayer
    and #$01
    sta <zTemp00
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
    adc SwoopAndClimb0EBFSteps,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    jsr SwoopAndClimb0EBFStepD373
    txa
    asl a
    tay
    rep #$20
    .a16
    sec
    lda OBJ_VY,y
    sbc #$0010
    sta OBJ_VY,y
    sep #$20
    .a8
    bmi @at0
    ldy #$04
    CALL FaceAndAnimate0EBF
    txa
    asl a
    tay
    lda OBJ_VX+1,y
    rol a
    rol a
    and #$01
    eor <zTemp00
    beq @at1
    lda #$4F
    sta OBJ_FRAME,x
    rts
@at0:
    jsr SwoopAndClimb0EBFStepD398
    ldy #$04
    CALL FaceAndAnimate0EBF
    CALL SoundEveryFourthFrame0EBF
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @at1
    lda OBJ_Y,y
    cmp OBJ_WORK_J,x
    bcs @at1
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original SwoopAndClimb0EBFStepD398 71:D398
; WHAT IT DOES: When the Y speed's high byte is below -2, sets it to -3 with a zero low byte (Stage 09's overlay).
; HOW: OBJ_VY's high byte alone is compared (byte data); OBJ_VY = $FD00 is one 16-bit store (stores do not change flags; the 16-bit lda's N Z are put back by the reload of A = $FD that the original leaves).
; Entry: X object. Exit: as the last instruction left them.
SwoopAndClimb0EBFStepD398:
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
    xba
@at0:
    rts

; @original SwoopAndClimb0EBFStepD373 71:D373
; WHAT IT DOES: Limits the X speed's high byte to -2 .. 1 (a speed past either end becomes the end with a zero low byte; Stage 09's overlay).
; HOW: OBJ_VX's high byte alone is compared (byte data); OBJ_VX = $0200 or $FE00 is one 16-bit store (A = the high byte and N Z from it are reproduced by xba).
; Entry: X object. Exit: as the last instruction left them.
SwoopAndClimb0EBFStepD373:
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
    xba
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
    xba
    rts

; @original HoverThenSwoop0EC0 71:DAF7
; WHAT IT DOES: Bobs along; near the player, now and then swoops at one of eight speeds (state on).
; HOW: The frame list pointer and the $0040 are 16-bit stores; zProduct1-2 go to OBJ_VY as one 16-bit copy (the CALL after loses N Z); the swoop's OBJ_VX and OBJ_VY are 16-bit loads from the table (X holds the doubled slot inside the run and is restored).
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc bytes HoverThenSwoop0EC0Swoops 71:DB66 32
; @disc bytes Frames0EC0_35D 71:DB5D 10
HoverThenSwoop0EC0:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames0EC0_35D)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    rep #$20
    .a16
    lda #$0040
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
    lda <zProduct1
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    inc OBJ_WORK_D,x
    CALL VecApplyVelocityX
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs @at0
    CALL VecNextRandom
    cmp #$02
    bcs @at0
    CALL VecNextRandom
    and #$07
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda HoverThenSwoop0EC0Swoops,y
    sta OBJ_VX,x
    lda HoverThenSwoop0EC0Swoops+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda OBJ_FACING_LEFT,x
    beq @at1
    CALL VecNegateVelocityX
@at1:
    inc OBJ_STATE,x
@at0:
    rts

; @original StepOffThenWake0EC0 71:DCBF
; WHAT IT DOES: Steps forward four times at frame 3 of its list, slowing; then, when the player's flags allow, wakes.
; HOW: The frame list pointer is a 16-bit store; OBJ_VX = $0170 is a 16-bit store; OBJ_VX gets -4 added as a 16-bit add (N identical for the bpl; the following instructions load A) and is zeroed as a 16-bit store.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc bytes Frames0EC0_525 71:DD25 10
StepOffThenWake0EC0:
.a8
.i8
    lda OBJ_WORK_F,x
    cmp #$04
    bcs @at0
    rep #$20
    .a16
    lda #.loword(Frames0EC0_525)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at0
    lda OBJ_FRAME,x
    cmp #$03
    bne @at0
    inc OBJ_WORK_F,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0170
    sta OBJ_VX,y
    sep #$20
    .a8
    bra @at1
@at0:
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_VX,y
    adc #$FFFC
    sta OBJ_VX,y
    sep #$20
    .a8
    bpl @at1
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
    .a8
    lda OBJ_WORK_F,x
    cmp #$04
    bne @at1
    lda RichterColumnHit
    ora RichterColumnHit+1
    ora RichterColumnHit+2
    and #$01
    beq @at1
    lda OBJ_LOOP_FLAGS,x
    and #$FE
    sta OBJ_LOOP_FLAGS,x
    inc OBJ_STATE,x
@at1:
    CALL VecApplyVelocityX
    rts

; @original OrbitSlot1F_101D 71:C4E8
; WHAT IT DOES: Orbits slot $1F at a widening radius until a hard hit; then state on.
; HOW: The frame list pointer is a 16-bit store; OBJ_VY is halved with the sign kept as a 16-bit arithmetic shift right (C = the sign comes from cmp #$8000); OBJ_WORK_E/F are separate byte arrays, handled as bytes.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 10
; @disc bytes Frames101D_54D 71:C54D 62
OrbitSlot1F_101D:
.a8
.i8
    lda OBJ_WORK_E,x
    cmp #$78
    bcs @at0
    lda OBJ_WORK_F,x
    clc
    adc #$40
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    adc #$00
    sta OBJ_WORK_E,x
@at0:
    rep #$20
    .a16
    lda #.loword(Frames101D_54D)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    ldy #$1F
    CALL VecCopyObjectPlaceBack
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    cmp #$8000
    ror a
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    CALL VecApplyVelocity
    lda OBJ_WORK_D,x
    sec
    sbc #$01
    sta OBJ_WORK_D,x
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at1
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original SwoopAndClimb117B 70:B761
; WHAT IT DOES: Swoops toward the player: first falling (turning frame while moving the other way), then climbing to Y OBJ_WORK_J.
; HOW: OBJ_VX gets the step added and OBJ_VY gets $10 subtracted as 16-bit operations (C V N as the original; Z and A are loaded over by the next instructions); OBJ_VX's high byte alone is rotated for its sign (byte data).
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 11
; @disc bytes SwoopAndClimb117BSteps 70:B7C8 4
SwoopAndClimb117B:
.a8
.i8
    CALL VecApplyVelocity
    CALL VecSideOfPlayer
    and #$01
    sta <zTemp00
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
    adc SwoopAndClimb117BSteps,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL ClampSpeedX117B
    txa
    asl a
    tay
    rep #$20
    .a16
    sec
    lda OBJ_VY,y
    sbc #$0010
    sta OBJ_VY,y
    sep #$20
    .a8
    bmi @at0
    ldy #$04
    CALL StepFramesFacingPlayerD
    txa
    asl a
    tay
    lda OBJ_VX+1,y
    rol a
    rol a
    and #$01
    eor <zTemp00
    beq @at1
    lda #$04
    sta OBJ_FRAME,x
    rts
@at0:
    CALL CapRiseSpeed117B
    ldy #$04
    CALL StepFramesFacingPlayerD
    CALL SoundEveryFourthFrameC
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @at1
    lda OBJ_Y,y
    cmp OBJ_WORK_J,x
    bcs @at1
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original ShatterEight117D 71:C1E4
; WHAT IT DOES: Clears the neighbouring parts and scatters 8 pieces with their waits and speeds, then becomes kind $9C.
; HOW: Each piece's OBJ_VX and OBJ_VY are 16-bit stores of the table's two big-endian bytes (loaded as a word and swapped with xba); OBJ_Y's high byte alone is tested (byte data).
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc bytes ShatterEight117DPieces 71:C247 48
ShatterEight117D:
.a8
.i8
    txa
    tay
    iny
    CALL VecClearObjectInY
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    beq @at0
    JUMP VecClearObject
@at0:
    CLY_KEEP
@at2:
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$2D
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    stx <zClimbStepBefore
    lda <zBurstCount
    asl a
    sta <zTemp00
    asl a
    clc
    adc <zTemp00
    tax
    lda ShatterEight117DPieces,x
    sta OBJ_WORK_D,y
    lda ShatterEight117DPieces+1,x
    sta OBJ_WORK_E,y
    tya
    asl a
    tay
    rep #$20
    .a16
    lda ShatterEight117DPieces+2,x
    xba
    sta OBJ_VX,y
    lda ShatterEight117DPieces+4,x
    xba
    sta OBJ_VY,y
    sep #$20
    .a8
    ldx <zClimbStepBefore
    ldy <zBurstCount
    iny
    cpy #$08
    bcc @at2
@at1:
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @original SlideWhileList161D 71:C7AA
; WHAT IT DOES: Slides during steps 9-13 (sound at 9), speeding by facing until a wall; at the list's end state 3.
; HOW: The frame list pointer is a 16-bit store; OBJ_VX is tested for zero as one word (Z identical), zeroed as a 16-bit store (A and flags kept with pha/php) and gets the step added as a 16-bit add (C V N identical; A = the sum's high byte and Z reproduced by xba).
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 14
; @disc bytes SlideWhileList161DSteps 71:C7A6 4
; @disc bytes Frames161E_00C 71:C80C 42
SlideWhileList161D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames161E_00C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @lb3
    brl @at0
@lb3:
    lda OBJ_ANIM_STEP,x
    cmp #$09
    bcs @lb2
    brl @at1
@lb2:
    cmp #$0E
    bcc @lb1
    brl @at1
@lb1:
    cmp #$09
    bne @at2
    lda OBJ_ANIM_TIMER,x
    cmp #$10
    bne @at2
    lda #$1F
    CALL VecSoundIfOnFirstScreen
@at2:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    sep #$20
    .a8
    beq @at1
    lda #$0C
    sta <zProduct1
    CALL BounceAtWalls
    bcc @at3
    php
    pha
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
    .a8
    pla
    plp
    rts
@at3:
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
    adc SlideWhileList161DSteps,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    rts
@at0:
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original BobbingLift161E 71:CE50
; WHAT IT DOES: A lift that carries the player, swinging OBJ_WORK_E between 0 and $A0 and turning at each end.
; HOW: The speed from the table is one 16-bit copy into OBJ_VY (A = its high byte and N Z from it reproduced by xba); the slot doubled in X inside the run and restored.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc bytes BobbingLift161ESpeeds 71:CEB4 4
BobbingLift161E:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$50
    sta OBJ_WORK_E,x
@at5:
    ldy OBJ_WORK_D,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda BobbingLift161ESpeeds,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    xba
@at4:
    rts
@at0:
    CALL VecApplyVelocityY
    CALL PushWithin161E
    lda OBJ_START_ARG,x
    beq @at1
    CALL StepList161F_03A
    bra @at2
@at1:
    CALL StepList161F_052
@at2:
    lda OBJ_WORK_D,x
    beq @at3
    lda OBJ_WORK_F,x
    eor #$80
    sta OBJ_WORK_F,x
    beq @at4
    inc OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    cmp #$A0
    bne @at4
    stz OBJ_WORK_D,x
    bra @at5
@at3:
    lda OBJ_WORK_F,x
    eor #$80
    sta OBJ_WORK_F,x
    beq @at4
    dec OBJ_WORK_E,x
    bne @at4
    lda #$02
    sta OBJ_WORK_D,x
    bra @at5
