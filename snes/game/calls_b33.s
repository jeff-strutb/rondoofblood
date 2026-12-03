; Object calls, calls_b33: asm/rondo/object/calls_b33.s converted for the SA-1 (5 routines).
.p816
.include "state.inc"
.export DoorWithSecret0EBB, BrakeSlide0F6C, ShieldPartByLeader117E, SpewAndSettle13FA, ConveyorByCharacter161E

.segment "CODE"
.a8
.i8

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

; @original DoorWithSecret0EBB 70:B098
; WHAT IT DOES: A route door (on zField82 3 first needing the kind 7 catch); the argument's high digit picks a list channel, else arguments 2-5 fade the music.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
DoorWithSecret0EBB:
    .a8
    .i8
    lda <zField82
    cmp #$03
    bne @at0
    lda OBJ_WORK_F,x
    bne @at0
    lda OBJ_KIND+5
    cmp #$07
    bne @at1
    lda #$01
    sta PlayerKind7Caught
    inc OBJ_WORK_F,x
    rts
@at0:
    lda StageDoorHeld
    eor #$01
    and PlayerDoorReady
    beq @at1
    lda OBJ_HIT_TAKEN,x
    beq @at1
    cmp #$03
    bcs @at1
    lda OBJ_START_ARG,x
    and #$0F
    inc a
    sta <zField8C
    lda #$03
    sta <zSubStep
    inc OBJ_STATE,x
    lda #$40
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    and #$F0
    beq @at2
    cmp #$F0
    beq @at1
    lsr a
    lsr a
    lsr a
    lsr a
    ora #$80
    phx
    ldx #$06
    CALL VecStartListChannelKind2
    plx
@at1:
    rts
@at2:
    lda OBJ_START_ARG,x
    cmp #$02
    bcc @at1
    cmp #$06
    bcs @at1
    lda #$0C
    JUMP BiosCdFade

; @original BrakeSlide0F6C 70:BE22
; WHAT IT DOES: Slides, braking by the facing's step until it would turn back (or the list ends, or an edge): then hit-tested and $BD30.
; HOW: The calls in turn. Converted: a word's two bytes by the doubled slot (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. OBJ_VX += the brake's word is one 16-bit add (C V N as the original's high-byte add; A = the new high byte by XBA, which the sign test reads); OBJ_VX zeroed by one 16-bit store.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 61 63
; @disc bytes BrakeSlide0F6CBrakes 70:BE61 4
BrakeSlide0F6C:
    .a8
    .i8
    CALL VecApplyVelocityX
    CALL StepListByNumberTableC585
    beq @at0
    CALL ProbeTileSideBit1
    bcs @at0
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    lda OBJ_VX+1,x              ; the old high byte (the sign) for the test below
    sta <zTemp00
    rep #$20
    .a16
    lda OBJ_VX,x
    clc
    adc BrakeSlide0F6CBrakes,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    xba                         ; A the new high byte, as the original's last ADC leaves it
    eor <zTemp00
    and #$80
    bne @at0
    rts
@at0:
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$02
    sta OBJ_HITBOX_ON,x
    JUMP ChaseOrLeap0F6C_036

; @original ShieldPartByLeader117E 71:CE0E
; WHAT IT DOES: Rides the kind $2F object before it with the box for its frame (sound $12 when hit); gone without it.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc load stage 11
; @disc bytes ShieldPartByLeader117EBoxes 71:CE70 180
ShieldPartByLeader117E:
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
    CALL VecSoundCommand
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
    cmp #$2D
    bcs @at2
    asl a
    asl a
    tay
    lda ShieldPartByLeader117EBoxes,y
    sta OBJ_HITBOX_DX,x
    lda ShieldPartByLeader117EBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda ShieldPartByLeader117EBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda ShieldPartByLeader117EBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    lda OBJ_FACING_LEFT-1,x
    sta OBJ_FACING_LEFT,x
    lda OBJ_HITBOX_ON-1,x
    sta OBJ_HITBOX_ON,x
    lda OBJ_KIND-1,x
    cmp #$2F
    beq @at3
    JUMP VecClearObject
@at3:
    rts
@at2:
    stz OBJ_HITBOX_HALF_W,x
    stz OBJ_HITBOX_HALF_H,x
    rts

; @original SpewAndSettle13FA 70:AE36
; WHAT IT DOES: Fills the free slots with kind $9A bits along a ring, then becomes kind $88 at level X $20C.
; HOW: The calls in turn. Converted: a word's two bytes by the doubled slot (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. OBJ_X = $020C minus (screen byte : ScrollX low byte) is one 16-bit subtract; the lone high-byte accesses of OBJ_VX, OBJ_VY stay byte accesses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 76 78
; @disc bytes SpewAndSettle13FASteps 70:AE96 80
SpewAndSettle13FA:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    rts
@at0:
    lda OBJ_WORK_D,x
    and #$07
    asl a
    tay
    lda SpewAndSettle13FASteps,y
    WSTX OBJ_VX, 1
    lda SpewAndSettle13FASteps+1,y
    WSTX OBJ_VY, 1
    CALL VecApplyVelocity
    inc OBJ_WORK_D,x
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$9A
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_D,y
    CALL VecNextRandom
    and #$07
    sta OBJ_WORK_E,y
    bra @at0
@at1:
    lda #$88
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    WSTZX OBJ_VX, 1
    WSTZX OBJ_VY, 1
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX+0               ; A the screen byte over the scroll's low byte
    rep #$20
    .a16
    pha
    lda #$020C
    sec
    sbc 1,s
    sta OBJ_X,y
    pla
    sep #$20
    .a8
    lda #$A8
    WSTX OBJ_Y, 0
    rts

; @original ConveyorByCharacter161E 71:CF00
; WHAT IT DOES: At the player's height (exactly $1E) pushes them along, by direction, within a reach that depends on the character.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 14
; @disc bytes ConveyorByCharacter161EReaches 71:CF6B 8
; @disc bytes ConveyorByCharacter161EPushes 71:CF6D 6
ConveyorByCharacter161E:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
@at1:
    stz OBJ_WORK_D,x
    rts
@at0:
    CALL VecDistanceYToPlayer
    cmp #$1E
    bne @at1
    lda OBJ_WORK_D,x
    bne @at2
    CALL VecSideOfPlayer
    and #$01
    inc a
    asl a
    sta OBJ_WORK_D,x
@at2:
    lda OBJ_START_ARG,x
    sta <zBiosAl
    CALL VecSideOfPlayer
    pha
    lsr a
    bcs @at3
    lsr <zBiosAl
@at3:
    lda <zBiosAl
    and #$01
    tay
    pla
    lsr a
    bcs @at4
    iny
    iny
@at4:
    CALL VecDistanceXToPlayer
    clc
    adc <zCharacter
    clc
    adc <zCharacter
    cmp ConveyorByCharacter161EReaches,y
    beq @at5
    bcs @at1
@at6:
    ldy OBJ_WORK_D,x
    lda <zPlayerPush
    ora #$10
    sta <zPlayerPush
    lda ConveyorByCharacter161EPushes,y
    sta <zPushXLo
    lda ConveyorByCharacter161EPushes+1,y
    sta <zPushXHi
    rts
@at5:
    CALL VecSideOfPlayer
    and #$01
    inc a
    asl a
    sta OBJ_WORK_D,x
    bra @at6
