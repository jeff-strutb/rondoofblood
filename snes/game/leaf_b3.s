; Small leaf routines of the stage overlays (third group): asm/rondo/object/leaf_b3.s converted for the SA-1. The tables are the
; disc's, read at build time.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
; The object-table words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollX, ...) are reached by the slot doubled: in X (put on the stack and back)
; or in Y, once in a routine; where the original carries between the two bytes of a word the routine does it as one 16-bit operation.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export CalmSlots11To26_072C, ClampAngle088B, InWindow0CAC, StartByRoute0EBB
.export FallUpToSpeed7_0EBB, BobByTable0EBC, NotePlaceAbovePrevious0EBC, LevelXBefore150_0EBE
.export DriftWithScroll0EBF, WaitThenState3_101B, SlowByFacing101B, CountToState4_101E
.export MoveWithScrollY1020, RestartWhenAboveSlot12_10CC, FarOffScreenX117B, CountOnScreenToState4_117F
.export NextWaitToState3_117F, NextSubstateOrState2_12DB, RasterWhenLow12DB, CountToState4_12DC
.export NextSubstateOfEight12DC, ThrowUp12DC, SpinCount12DC, LaunchUpByFacing12DC
.export HitToState5_13FB, CountThenState4_161D, StartAtLevelX100_18DB, StartWhenSlot18Step7_18DB
.export HitBoxByAnimationStep18DB

.segment "CODE"
.a8
.i8

; @original CalmSlots11To26_072C 70:BB7E
; WHAT IT DOES: Keeps only bits $87 of OBJ_PACE in slots $11 to $26, stops this object, sets OBJ_WORK_I 3 and counts its substate
; (secret stage 03's overlay).
; HOW: Loads, compares and stores in turn. 16-bit: OBJ_VY cleared as one word (A and flags differ and are dead).
; Entry: X object. Exit: X kept; no caller reads a register after it.
CalmSlots11To26_072C:
.a8
.i8
    ldy #$11
@at0:
    lda OBJ_PACE,y
    and #$87
    sta OBJ_PACE,y
    iny
    cpy #$27
    bcc @at0
    stz OBJ_HITBOX_ON,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$03
    sta OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
    rts

; @original ClampAngle088B 70:B458
; WHAT IT DOES: Narrows an angle in A: under $40 to 0, $40 to $7F to $80, $A0 to $BF to $A0, $C0 to $DF to $E0 (secret stage 04's
; overlay).
; HOW: Loads, compares and stores in turn.
; Entry: A the angle. Exit: A the angle clamped; X and Y kept.
ClampAngle088B:
.a8
.i8
    cmp #$C0
    bcs @at0
    cmp #$40
    bcc @at1
    cmp #$80
    bcc @at2
    cmp #$A0
    bcc @at3
    lda #$A0
@at3:
    rts
@at2:
    lda #$80
    rts
@at0:
    cmp #$E0
    bcs @at3
    lda #$E0
    rts
@at1:
    CLA_KEEP
    rts

; @original InWindow0CAC 70:B8B4
; WHAT IT DOES: C set when the object's place is within X $7F-$81 and Y $1F-$21 (secret stage 07's overlay).
; HOW: Loads, compares and stores in turn. 16-bit: none; the low bytes of OBJ_X and OBJ_Y are compared with constants on their own (byte data), by the slot doubled in Y (kept on the stack).
; Entry: X object. Exit: C the answer; X kept.
InWindow0CAC:
.a8
.i8
    phy
    txa
    asl a
    tay
    lda OBJ_X,y
    cmp #$7F
    bcc @at0
    cmp #$82
    bcs @at0
    lda OBJ_Y,y
    cmp #$1F
    bcc @at0
    cmp #$22
    bcs @at0
    ply
    sec
    rts
@at0:
    ply
    clc
    rts

; @original StartByRoute0EBB 70:B12F
; WHAT IT DOES: While zField8C's bit 7 is clear: the state counted on and OBJ_WORK_D $40; start arguments 2 to 5 count it once more
; (Stage 09's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
StartByRoute0EBB:
.a8
.i8
    lda <zField8C
    bmi @at0
    inc OBJ_STATE,x
    lda #$40
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    and #$0F
    cmp #$02
    bcc @at1
    cmp #$06
    bcc @at2
@at1:
    bra @at0
@at2:
    inc OBJ_STATE,x
@at0:
    rts

; @original FallUpToSpeed7_0EBB 70:B3E4
; WHAT IT DOES: Gravity of $48 a frame until the Y speed reaches 7 (Stage 09's overlay).
; HOW: Loads, compares and stores in turn. 16-bit: the add of $0048 to the word OBJ_VY in one add (the original's carry into the high byte); the high byte alone is tested first (byte data). Also 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: X kept; no caller reads a register after it.
FallUpToSpeed7_0EBB:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_VY+1,y
    bmi @at0
    cmp #$07
    bcs @at1
@at0:
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$0048
    sta OBJ_VY,y
    sep #$20
.a8
@at1:
    rts

; @original BobByTable0EBC 70:B8FE
; WHAT IT DOES: While OBJ_WORK_E's bit 7 is set, moves the object down by the table's step and counts it on, 16 steps (Stage 09's
; overlay).
; HOW: Loads, compares and stores in turn. 16-bit: none; the step is added to OBJ_Y's low byte only, with no carry into the high byte (byte data).
; Entry: X object. Exit: X kept; no caller reads a register after it.
; BobByTable0EBCSteps: the Y step, 16
; @disc load scene 60
; @disc bytes BobByTable0EBCSteps 70:B91C 16
BobByTable0EBC:
.a8
.i8
    lda OBJ_WORK_E,x
    bpl @at0
    and #$7F
    tay
    cpy #$10
    beq @at1
    lda BobByTable0EBCSteps,y
    clc
    phx
    pha
    txa
    asl a
    tax
    pla
    adc OBJ_Y,x                 ; the low byte alone (the original does not carry into the high byte)
    sta OBJ_Y,x
    plx
    inc OBJ_WORK_E,x
    rts
@at1:
    stz OBJ_WORK_E,x
@at0:
    rts

; @original NotePlaceAbovePrevious0EBC 70:BE73
; WHAT IT DOES: Keeps the place 18 dots above the slot before in OBJ_WORK_D to G (Stage 09's overlay).
; HOW: Loads, compares and stores in turn. 16-bit: the previous slot's OBJ_Y plus $FFEE is one 16-bit add (C the add's, kept to the exit by the loads and stores after it); its low and high bytes then go to OBJ_WORK_D and E (xba); OBJ_X is read as a word and split the same way.
; Entry: X object. Exit: C from the Y add (PlaceByOffsets0EBC adds it); X kept.
NotePlaceAbovePrevious0EBC:
.a8
.i8
    phy
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_Y-2,y               ; the slot before's Y
    clc
    adc #$FFEE                  ; less 18 dots
    sep #$20
.a8
    sta OBJ_WORK_D,x
    xba
    sta OBJ_WORK_E,x
    rep #$20
.a16
    lda OBJ_X-2,y
    sep #$20
.a8
    sta OBJ_WORK_F,x
    xba
    sta OBJ_WORK_G,x
    ply
    rts

; @original LevelXBefore150_0EBE 71:C9EF
; WHAT IT DOES: C set while the object's level X is under $150 (Stage 09's overlay).
; HOW: Loads, compares and stores in turn. 16-bit: the scroll's screen and low byte (as one word) plus OBJ_X in one add; its low byte to zTemp00 (the Exit says so) and its high byte (xba, N and Z from it) tested. Also 16-bit: OBJ_X handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: C the answer; X kept; zTemp00 the low byte.
LevelXBefore150_0EBE:
.a8
.i8
    phx
    txa
    asl a
    tax
    lda ScrollXHiScreen
    xba
    lda ScrollX                 ; B:A the scroll's screen and low byte
    rep #$20
.a16
    clc
    adc OBJ_X,x
    sep #$20
.a8
    sta <zTemp00
    plx
    xba                         ; A the high byte of the sum, N from it
    bmi @at0
    cmp #$01
    bcc @at0
    bne @at1
    lda <zTemp00
    cmp #$50
    bcs @at1
@at0:
    sec
    rts
@at1:
    clc
    rts

; @original DriftWithScroll0EBF 71:D676
; WHAT IT DOES: While the screen scrolls along X, moves the object by the table's word for the direction (Stage 09's overlay).
; HOW: Loads, compares and stores in turn. 16-bit: OBJ_X plus the table's word in one add.
; Entry: X object. Exit: X kept; no caller reads a register after it.
; DriftWithScroll0EBFDrifts: the move by scroll direction, a word each
; @disc load scene 60
; @disc bytes DriftWithScroll0EBFDrifts 71:D695 4
DriftWithScroll0EBF:
.a8
.i8
    lda ScrollSpeedX
    beq @at0
    rol a
    rol a
    and #$01
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    clc
    adc DriftWithScroll0EBFDrifts,y
    sta OBJ_X,x
    sep #$20
.a8
    plx
@at0:
    rts

; @original WaitThenState3_101B 70:B107
; WHAT IT DOES: Counts OBJ_WORK_H down; at zero restarts the animation, sets the count 104 and goes to state 3 (Stage 0A's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
WaitThenState3_101B:
.a8
.i8
    lda OBJ_WORK_H,x
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$68
    sta OBJ_WORK_H,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at0:
    dec OBJ_WORK_H,x
    rts

; @original SlowByFacing101B 70:B580
; WHAT IT DOES: Takes the facing's step off the X speed (Stage 0A's overlay).
; HOW: Loads, compares and stores in turn. 16-bit: OBJ_VX less the table's word in one subtract.
; Entry: X object. Exit: X kept; no caller reads a register after it.
; SlowByFacing101BSteps: the step by facing, a word each
; @disc load scene 66
; @disc bytes SlowByFacing101BSteps 70:B59B 4
SlowByFacing101B:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    and #$01
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_VX,x
    sec
    sbc SlowByFacing101BSteps,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    rts

; @original CountToState4_101E 71:C9EB
; WHAT IT DOES: Counts OBJ_WORK_K down (C clear); at zero sets it to 192, clears OBJ_WORK_P and goes to state 4 (C set).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: C the answer; X kept.
CountToState4_101E:
.a8
.i8
    lda OBJ_WORK_K,x
    bne @at0
    stz OBJ_WORK_P,x
    lda #$C0
    sta OBJ_WORK_K,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    sec
    rts
@at0:
    dec OBJ_WORK_K,x
    clc
    rts

; @original MoveWithScrollY1020 71:DA3E
; WHAT IT DOES: Adds this frame's scroll speed along Y to the object's Y (Stage 0A's overlay).
; HOW: Loads, compares and stores in turn. 16-bit: the scroll's speed sign extended (and #$00FF, ora #$FF00 when negative) and added to the word OBJ_Y in one add; zTemp00 is no longer used. Also 16-bit: OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: X kept; no caller reads a register after it.
MoveWithScrollY1020:
.a8
.i8
    phx
    txa
    asl a
    tax
    lda ScrollSpeedY
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc @at0
    ora #$FF00                  ; the speed sign extended
@at0:
    clc
    adc OBJ_Y,x
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    rts

; @original RestartWhenAboveSlot12_10CC 70:BD39
; WHAT IT DOES: Once slot $12 is on the first screen below this object, restarts the animation and counts the substate (secret
; stage 0A's overlay).
; HOW: Loads, compares and stores in turn. 16-bit: none; OBJ_Y's high byte of slot 18 is tested and the low bytes compared on their own (byte data).
; Entry: X object. Exit: X kept; no caller reads a register after it.
RestartWhenAboveSlot12_10CC:
.a8
.i8
    lda OBJ_Y+37
    bne @at0
    phx
    txa
    asl a
    tax
    lda OBJ_Y,x                 ; the low byte alone, against slot 18's
    plx
    cmp OBJ_Y+36
    bcs @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original FarOffScreenX117B 70:B178
; WHAT IT DOES: C set when the object is more than 32 dots off the screen along X (Stage 0B's overlay).
; HOW: Loads, compares and stores in turn. 16-bit: OBJ_X read as a word: sign test (N), then compares with $0120 and $FFE0 give the C the original's byte tests gave; C the answer.
; Entry: X object. Exit: C the answer; X kept.
FarOffScreenX117B:
.a8
.i8
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    bmi @at1                    ; behind the screen's left edge
    cmp #$0120                  ; C: $120 or more
    bcs @at2
@at0:
.a16
    sep #$20
.a8
    plx
    clc
    rts
@at1:
.a16
    cmp #$FFE0
    bcs @at0                    ; no more than 32 dots behind
@at2:
.a16
    sep #$20
.a8
    plx
    sec
    rts

; @original CountOnScreenToState4_117F 71:D486
; WHAT IT DOES: On the first screen, counts OBJ_WORK_E down (C clear); at zero state 4 (C set) (Stage 0B's overlay).
; HOW: Loads, compares and stores in turn. 16-bit: OBJ_X read as a word, its high byte (xba, Z from it) tested.
; Entry: X object. Exit: C the answer; X kept.
CountOnScreenToState4_117F:
.a8
.i8
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sep #$20
.a8
    plx
    xba
    bne @at0
    lda OBJ_WORK_E,x
    beq @at1
    dec OBJ_WORK_E,x
@at0:
    clc
    rts
@at1:
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    sec
    rts

; @original NextWaitToState3_117F 71:D65D
; WHAT IT DOES: State 3 with the animation restarted and the next of four counts in OBJ_WORK_E (Stage 0B's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
; NextWaitToState3_117FCounts: OBJ_WORK_E by OBJ_WORK_G's low two bits
; @disc load scene 72
; @disc bytes NextWaitToState3_117FCounts 71:D678 4
NextWaitToState3_117F:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    and #$03
    tay
    lda NextWaitToState3_117FCounts,y
    sta OBJ_WORK_E,x
    rts

; @original NextSubstateOrState2_12DB 70:B559
; WHAT IT DOES: The next substate of a cycle of eight (OBJ_WORK_I); a 0 in the cycle means state 2 (Stage 0C's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
; NextSubstateOrState2_12DBCycle: the substates in turn
; @disc load scene 75
; @disc bytes NextSubstateOrState2_12DBCycle 70:B570 8
NextSubstateOrState2_12DB:
.a8
.i8
    lda OBJ_WORK_I,x
    and #$07
    tay
    lda NextSubstateOrState2_12DBCycle,y
    sta OBJ_SUBSTATE,x
    bne @at0
    lda #$02
    sta OBJ_STATE,x
@at0:
    inc OBJ_WORK_I,x
    rts

; @original RasterWhenLow12DB 70:B687
; WHAT IT DOES: Raster effect $0B from line $C0 while the object is low on the first screen, else none (Stage 0C's overlay).
; HOW: Loads, compares and stores in turn. 16-bit: OBJ_Y read as a word: Y - $7E below $82 (C clear) means the high byte 0 and the low byte $7E or more.
; Entry: X object. Exit: X kept; no caller reads a register after it.
RasterWhenLow12DB:
.a8
.i8
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc #$007E
    cmp #$0082                  ; C clear: Y from $7E to $FF
    sep #$20
.a8
    plx
    bcs @at0
    lda #$0B
    sta <zRasterEffect
    lda #$C0
    sta <zRasterArg
    rts
@at0:
    stz <zRasterEffect
    stz <zRasterArg
    rts

; @original CountToState4_12DC 70:BCDB
; WHAT IT DOES: Counts OBJ_WORK_K down (C clear); at zero sets it to 128, clears OBJ_WORK_P and goes to state 4 (C set).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: C the answer; X kept.
CountToState4_12DC:
.a8
.i8
    lda OBJ_WORK_K,x
    bne @at0
    stz OBJ_WORK_P,x
    lda #$80
    sta OBJ_WORK_K,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    sec
    rts
@at0:
    dec OBJ_WORK_K,x
    clc
    rts

; @original NextSubstateOfEight12DC 70:BD48
; WHAT IT DOES: The next substate of a cycle of eight (OBJ_WORK_N), the animation restarted (Stage 0C's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
; NextSubstateOfEight12DCCycle: the substates in turn
; @disc load scene 75
; @disc bytes NextSubstateOfEight12DCCycle 70:BD61 8
NextSubstateOfEight12DC:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_WORK_P,x
    lda OBJ_WORK_N,x
    and #$07
    tay
    lda NextSubstateOfEight12DCCycle,y
    sta OBJ_SUBSTATE,x
    inc OBJ_WORK_N,x
    rts

; @original ThrowUp12DC 70:BE2F
; WHAT IT DOES: No X speed, an upward speed of -7, OBJ_WORK_L 48, substate on (Stage 0C's overlay).
; HOW: Loads, compares and stores in turn. 16-bit: OBJ_VX cleared and OBJ_VY set to $F900 as words.
; Entry: X object. Exit: X kept; no caller reads a register after it.
ThrowUp12DC:
.a8
.i8
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    stz OBJ_VX,x
    lda #$F900
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_L,x
    inc OBJ_SUBSTATE,x
    rts

; @original SpinCount12DC 70:BE48
; WHAT IT DOES: Adds 6 to OBJ_WORK_D and counts OBJ_WORK_L; at zero sets it to 28 and counts the substate (Stage 0C's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
SpinCount12DC:
.a8
.i8
    lda OBJ_WORK_D,x
    clc
    adc #$06
    sta OBJ_WORK_D,x
    dec OBJ_WORK_L,x
    bne @at0
    lda #$1C
    sta OBJ_WORK_L,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LaunchUpByFacing12DC 70:BEC2
; WHAT IT DOES: The X speed of its facing (both bytes the same table byte), an upward speed of -7.25, the substate counted on
; (Stage 0C's overlay).
; HOW: Loads, compares and stores in turn. 16-bit: OBJ_VX set to the table byte twice (B:A) and OBJ_VY to $F8C0, as words.
; Entry: X object. Exit: X kept; no caller reads a register after it.
; LaunchUpByFacing12DCSpeeds: the X speed's byte by facing, a word each
; @disc load scene 75
; @disc bytes LaunchUpByFacing12DCSpeeds 70:BEE2 3
LaunchUpByFacing12DC:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    lda LaunchUpByFacing12DCSpeeds,y
    xba
    lda LaunchUpByFacing12DCSpeeds,y
    rep #$20
.a16
    sta OBJ_VX,x                ; both bytes the table byte
    lda #$F8C0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    inc OBJ_SUBSTATE,x
    rts

; @original HitToState5_13FB 70:B2F5
; WHAT IT DOES: Under state 5, once hit: OBJ_WORK_L cleared, state 5 (secret stage 0C's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
HitToState5_13FB:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$05
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    stz OBJ_WORK_L,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original CountThenState4_161D 71:C6A6
; WHAT IT DOES: Counts OBJ_WORK_H down (C clear); at zero goes to state 4 and loads the next count by OBJ_WORK_G (C set)
; (Stage 0E's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: C the answer; X kept.
; CountThenState4_161DCounts: the next count by OBJ_WORK_G's low two bits
; @disc load scene 81
; @disc bytes CountThenState4_161DCounts 71:C6C6 4
CountThenState4_161D:
.a8
.i8
    lda OBJ_WORK_H,x
    beq @at0
    dec OBJ_WORK_H,x
    clc
    rts
@at0:
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    lda OBJ_WORK_G,x
    and #$03
    tay
    lda CountThenState4_161DCounts,y
    sta OBJ_WORK_H,x
    sec
    rts

; @original StartAtLevelX100_18DB 70:B203
; WHAT IT DOES: When the scroll is exactly at level X $100, stops it there (ScrollXMaxHi 1), sets OBJ_WORK_E 96, substate on
; (Stage 10's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
StartAtLevelX100_18DB:
.a8
.i8
    lda ScrollXHiScreen
    cmp #$01
    bne @at0
    lda ScrollX
    bne @at0
    lda #$01
    sta ScrollXMaxHi
    lda #$60
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StartWhenSlot18Step7_18DB 70:B30D
; WHAT IT DOES: When slot $18 reaches animation step 7: frame 1, attribute $10, OBJ_WORK_E 16, substate on (Stage 10's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
StartWhenSlot18Step7_18DB:
.a8
.i8
    lda OBJ_ANIM_STEP+24
    cmp #$07
    bne @at0
    lda #$01
    sta OBJ_FRAME,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    lda #$10
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original HitBoxByAnimationStep18DB 70:B394
; WHAT IT DOES: The hit box on only in animation steps 6 to 11; else off with attribute $10 (Stage 10's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
HitBoxByAnimationStep18DB:
.a8
.i8
    lda OBJ_ANIM_STEP,x
    cmp #$06
    bcc @at0
    cmp #$0C
    bcs @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    stz OBJ_SPRITE_ATTR,x
    rts
@at0:
    stz OBJ_HITBOX_ON,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    rts

