; calls_b18.s: asm/rondo/object/calls_b18.s converted for the SA-1 (snes/game/CONVENTIONS.md): 12 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export LaunchByPattern072C, ArcAndSpin0EBD, LoadAtTopOrFace0EBE, TossThenBecome9B0EBE
.export DoorByHit117B, KnockedLoose117D, NextSubstateByHeight117D, AccelerateToSpeed117E
.export ChargeUntilListEnds117F, TurnQuarterAlt12DE, BobAndCount161B, StopMusicOnStep18DB

.segment "CODE"
.a8
.i8

; @disc load scene 5 0 25 27
; @disc bytes LaunchByPattern072CVxHi 70:B46E 192
; @disc bytes LaunchByPattern072CVxLo 70:B52E 192
; @disc bytes LaunchByPattern072CVyHi 70:B5EE 192
; @disc bytes LaunchByPattern072CVyLo 70:B6AE 192
; @disc bytes LaunchByPattern072CPatterns 70:BE24 21
; @disc bytes List072C_BEFD 70:BEFD 11
; @original LaunchByPattern072C 70:BEC4
; WHAT IT DOES: Animates, hit-tested, moving at the speeds the pattern for OBJ_WORK_D picks, then $BE56.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back).
; The frame lists are @disc tables of this file, and the list pointer is their native address. 16-bit: a pointer or table word copied by one 16-bit load and store. 16-bit: OBJ_VX and OBJ_VY are each built from the two byte tables (high with xba, low) and stored as one word.
; Entry: X object. Exit: as the last call, compare or load left them.
LaunchByPattern072C:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List072C_BEFD)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda #$02
    sta OBJ_HITBOX_ON,x
    ldy OBJ_WORK_D,x
    lda LaunchByPattern072CPatterns,y
    clc
    adc #$04
    tay
    phx
    txa
    asl a
    tax
    lda LaunchByPattern072CVxHi,y
    xba
    lda LaunchByPattern072CVxLo,y
    rep #$20
.a16
    sta OBJ_VX,x
    sep #$20
.a8
    lda LaunchByPattern072CVyHi,y
    xba
    lda LaunchByPattern072CVyLo,y
    rep #$20
.a16
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    CALL VecApplyVelocity
    CALL BurstAtHeightE0
    rts

; @disc load stage 9
; @disc bytes List0EBD_C52D 71:C52D 9
; @original ArcAndSpin0EBD 71:C635
; WHAT IT DOES: Moves out at angle OBJ_WORK_P, which turns by $60/256 each count; at $F0 cleared.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address. 16-bit: a pointer or table word copied by one 16-bit load and store. 16-bit: the speed word zTemp00-01 ($0180) stored in one 16-bit store; the angle (OBJ_WORK_P over OBJ_WORK_O, put together with xba) plus $0060 is one 16-bit add, A the high byte by xba for the compare.
; Entry: X object. Exit: as the last call, compare or load left them.
ArcAndSpin0EBD:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List0EBD_C52D)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rep #$20
.a16
    lda #$0180
    sta <zTemp00                ; the speed word
    sep #$20
.a8
    lda OBJ_WORK_P,x
    CALL VecSetVelocityFromAngle
    lda OBJ_WORK_P,x
    xba
    lda OBJ_WORK_O,x            ; B:A the angle's whole part over its fraction
    rep #$20
.a16
    clc
    adc #$0060
    sep #$20
.a8
    sta OBJ_WORK_O,x
    xba
    sta OBJ_WORK_P,x
    cmp #$F0
    bcc @at0
    JUMP VecClearObject
@at0:
    CALL VecApplyVelocityX
    CALL VecApplyVelocityY
    rts

; @disc bytes LoadAtTopOrFace0EBEPlaces 71:C9E7 8
; @original LoadAtTopOrFace0EBE 71:C9AE
; WHAT IT DOES: Loads; with no start argument placed at one of four spots along the top, cleared if $C9EF says so, else facing the player.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back). 16-bit: OBJ_X copied from the table's word and OBJ_Y set to $0002 as words.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAtTopOrFace0EBE:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$50
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    bne @at0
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
    lda LoadAtTopOrFace0EBEPlaces,y
    sta OBJ_X,x
    lda #$0002
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    CALL LevelXBefore150_0EBE
    bcc @at1
    JUMP VecClearObject
@at1:
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @disc ptrs TossThenBecome9B0EBELists 71:CE4A 4
; @disc bytes List0EBE_CBFB 71:CBFB 3
; @disc bytes List0EBE_CBFE 71:CBFE 3
; @disc bytes List0EBE_CBE3 71:CBE3 7
; @disc bytes List0EBE_CBEA 71:CBEA 17
; @original TossThenBecome9B0EBE 71:CE11
; WHAT IT DOES: Loads moving away from or toward the player; falls animated for OBJ_WORK_E counts and then becomes kind $9B.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
TossThenBecome9B0EBE:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CALL VecSideOfPlayer
    and #$01
    beq @at1
    CALL VecNegateVelocityX
@at1:
    rts
@at0:
    dec OBJ_WORK_E,x
    bne @at2
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
@at2:
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
.a16
    lda TossThenBecome9B0EBELists,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original DoorByHit117B 70:B4DC
; WHAT IT DOES: A flagged door: a weak hit while it is open takes the route; start arguments other than 0 and 2 set zField82 to 3.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
DoorByHit117B:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$0C
    sta OBJ_HITBOX_HALF_W,x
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
    beq @at2
    cmp #$02
    beq @at2
    lda #$03
    sta <zField82
    bra @at2
@at2:
    lda #$80
    sta <zField8C
    lda #$03
    sta <zSubStep
@at1:
    rts

; @original KnockedLoose117D 71:C4AD
; WHAT IT DOES: Hit outside state 5: not hit-tested, the previous slot cleared, knocked upward, state 5.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back). 16-bit: OBJ_VX cleared and OBJ_VY set to $FE40 as words.
; Entry: X object. Exit: as the last call, compare or load left them.
KnockedLoose117D:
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

; @disc load stage 11
; @disc bytes NextSubstateByHeight117DCycles 71:C638 48
; @original NextSubstateByHeight117D 71:C5FF
; WHAT IT DOES: Far above or below: state 3 (every fourth time substate 3); near: the next substate from the list for the start argument.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
NextSubstateByHeight117D:
.a8
.i8
    CALL VecDistanceYToPlayer
    cmp #$18
    bcc @at0
    inc OBJ_WORK_I,x
    lda OBJ_WORK_I,x
    and #$03
    beq @at1
    lda #$03
    sta OBJ_STATE,x
    rts
@at1:
    lda #$03
    sta OBJ_SUBSTATE,x
    rts
@at0:
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    lda OBJ_WORK_I,x
    and #$0F
    clc
    adc <zTemp00
    tay
    lda NextSubstateByHeight117DCycles,y
    sta OBJ_SUBSTATE,x
    inc OBJ_WORK_I,x
    rts

; @disc bytes AccelerateToSpeed117ESteps 71:C907 8
; @disc bytes List117E_C8BE 71:C8BE 17
; @original AccelerateToSpeed117E 71:C8CF
; WHAT IT DOES: Animates and moves, adding to the X speed until it reaches the target for OBJ_WORK_D; then the state goes on.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back).
; The frame lists are @disc tables of this file, and the list pointer is their native address. 16-bit: a pointer or table word copied by one 16-bit load and store. 16-bit: OBJ_VX plus the table's word in one add and compared with the target word in one CMP (equality); N and Z of the exit differ (the callers read none).
; Entry: X object. Exit: as the last call, compare or load left them.
AccelerateToSpeed117E:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List117E_C8BE)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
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
    lda OBJ_VX,x
    clc
    adc AccelerateToSpeed117ESteps,y
    sta OBJ_VX,x
    cmp AccelerateToSpeed117ESteps+2,y
    sep #$20
.a8
    beq @at1
    plx
    rts
@at1:
    plx
    inc OBJ_STATE,x
    rts

; @disc bytes ChargeUntilListEnds117FSpeeds 71:D551 2
; @disc bytes List117F_D538 71:D538 25
; @original ChargeUntilListEnds117F 71:D500
; WHAT IT DOES: Runs the list at $D538, moving at the facing's speed on each new frame (sounds at step 8); at its end substate on.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back).
; The frame lists are @disc tables of this file, and the list pointer is their native address. 16-bit: a pointer or table word copied by one 16-bit load and store. 16-bit: none; OBJ_VX's high byte alone is stored (byte data).
; Entry: X object. Exit: as the last call, compare or load left them.
ChargeUntilListEnds117F:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List117F_D538)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    jmp @at1
@at0:
    bcc @at2
    lda OBJ_ANIM_STEP,x
    cmp #$08
    bne @at3
    lda #$E0
    CALL VecSoundCommand
    lda #$1A
    CALL VecSoundCommand
@at3:
    ldy OBJ_FACING_LEFT,x
    lda ChargeUntilListEnds117FSpeeds,y
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX+1,x              ; the high byte alone (byte data)
    plx
    JUMP ProbeHeightCall117F_46F
@at1:
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at2:
    rts

; @original TurnQuarterAlt12DE 71:C922
; WHAT IT DOES: TurnQuarter12DE with OBJ_WORK_G as the speed's low byte (zTemp00): the entry five bytes before it.
; HOW: The calls in turn.
; The original runs on into TurnQuarter12DE from here: its instructions follow (labels @tail, @off).
; Entry: X object. Exit: as the last call, compare or load left them.
TurnQuarterAlt12DE:
.a8
.i8
    lda OBJ_WORK_G,x
    sta <zTemp00
@tail:
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_I,x
    eor #$01
    ror a
    ror a
    and #$80
    pha
    sta <zTemp02
    lda #$01
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    pla
    cmp OBJ_WORK_D,x
    bne @t0
    inc OBJ_STATE,x
@t0:
    rts

; @disc load stage 14
; @disc bytes List161B_B2D9 70:B2D9 9
; @original BobAndCount161B 70:B2A1
; WHAT IT DOES: Bobs by the cosine of OBJ_WORK_D; after OBJ_WORK_E counts the state goes back.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back).
; The frame lists are @disc tables of this file, and the list pointer is their native address. 16-bit: a pointer or table word copied by one 16-bit load and store. 16-bit: the value word zTemp00-01 ($0100) in one store; OBJ_VY set from zProduct1-2 in one 16-bit copy. Also 16-bit: zTemp10, zTemp00, zProduct1, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
BobAndCount161B:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List161B_B2D9)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rep #$20
.a16
    lda #$0100
    sta <zTemp00                ; the value word
    sep #$20
.a8
    lda OBJ_WORK_D,x
    CALL VecScaleByCosine
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda <zProduct1
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    CALL VecApplyVelocityY
    lda OBJ_WORK_D,x
    clc
    adc #$02
    sta OBJ_WORK_D,x
    dec OBJ_WORK_E,x
    bne @at0
    dec OBJ_STATE,x
@at0:
    rts

; @original StopMusicOnStep18DB 70:B260
; WHAT IT DOES: At slot $18's animation step 7: list channel $81, the sound stopped, the CD track again, state on; before it, attribute $10.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
StopMusicOnStep18DB:
.a8
.i8
    lda OBJ_ANIM_STEP+24
    beq @at0
    cmp #$07
    beq @at1
    lda #$10
    sta OBJ_SPRITE_ATTR,x
@at0:
    rts
@at1:
    stz OBJ_FRAME,x
    phx
    lda #$81
    ldx #$05
    CALL VecStartListChannelKind2
    SMB_KEEP 4, <zField8E
    lda #$FE
    CALL VecSoundCommand
    RMB_KEEP 3, <zField8E
    RMB_KEEP 4, <zField8E
    CALL VecCdPlayAgain
    plx
    lda <zField8E
    ora #$04
    sta <zField8E
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

