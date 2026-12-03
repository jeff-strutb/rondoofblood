; Small leaf routines of the stage overlays (fourth group): asm/rondo/object/leaf_b4.s converted for the SA-1. The tables are the
; disc's, read at build time.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
; The object-table words by the slot doubled (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollX, ...) are reached through the macros of this file,
; which keep A, X, Y and the flags the original keeps.

.p816
.include "state.inc"
.include "slot.inc"

.export CountDown088B_573, SetWorkDOfSlots18To21_088B, CountDown088C_035, StartOnSlot16Frame0B4D
.export StoreYHigh0E0C, RasterByScreenSide0EBC, CountWord_FG_0EBC, LoopFlagBit00EBC_183
.export LoopFlagBit00EBC_18C, LowerSlotInY20_0EBD, HalveWorkKOnHit101E, HitToState5_101E
.export StateOnWhenSlot30Free101F, Slot18HitIs6Or9_10CC, TileColumnAdd12D0_264, TileRowStep12D0_271
.export TileRowStep12D0_282, TileColumnAdd12D0_2C0, TileRowStep12D0_2CD, TileRowStep12D0_2DE
.export TileRowStep12D0_431, TileRowFromIndex12D0, TileRowStore12D0, WaitThenSubstate12DB_578
.export AddWhileNotAt12DD, SubstateOn12DD, RasterFromLineBF_12DD, Slot16FrameIn74To76_12DF
.export StartOnScreen3_13FB, SubstateByWorkK13FB, WaitThenSubstate13FC_53A, WaitThenSubstate13FC_663
.export CountDown161D_3E3, Frame5Wait128_16CB, CountDown18DB_21D, CountDown18DB_63F
.export LeftOfSlot16_18DD, Raster1A_18DD, RasterBack_18DD, CountDown18DD_1DF

.segment "CODE"
.a8
.i8

; X := the slot in Y doubled, the old X on the stack; A lost, every flag kept (the counterpart of slot.inc's SLOT2F).
.macro SLOTY2XF
    phx
    php
    tya
    asl a
    tax
    plp
.endmacro

.macro LDW_X arr, off
    SLOT2F
    lda arr+off,y
    YKEEP
.endmacro

.macro LDW_Y arr, off
    SLOTY2XF
    lda arr+off,x
    XKEEP
.endmacro

.macro STW_X arr, off
    php
    xba
    SLOT2F
    xba
    sta arr+off,y
    YKEEP
    plp
.endmacro

.macro STW_Y arr, off
    php
    xba
    SLOTY2XF
    xba
    sta arr+off,x
    XKEEP
    plp
.endmacro

; @original CountDown088B_573 70:B573
; WHAT IT DOES: Counts OBJ_WORK_F; at zero the hit box off and state $12 (secret stage 04's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
CountDown088B_573:
    .a8
    .i8
    dec OBJ_WORK_F,x
    bne @at0
    stz OBJ_HITBOX_ON,x
    lda #$12
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original SetWorkDOfSlots18To21_088B 70:B76A
; WHAT IT DOES: OBJ_WORK_D 2 in slots $12 to $15 (secret stage 04's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: nothing. Exit: X kept; no caller reads a register after it.
SetWorkDOfSlots18To21_088B:
    .a8
    .i8
    ldy #$12
@at0:
    lda #$02
    sta OBJ_WORK_D,y
    iny
    cpy #$16
    bcc @at0
    rts

; @original CountDown088C_035 70:B835
; WHAT IT DOES: Counts OBJ_WORK_F; at zero sets it to 32 and counts the state (secret stage 04's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
CountDown088C_035:
    .a8
    .i8
    dec OBJ_WORK_F,x
    bne @at0
    lda #$20
    sta OBJ_WORK_F,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StartOnSlot16Frame0B4D 71:C02B
; WHAT IT DOES: When slot $10 shows frame $39: OBJ_WORK_D $2E, state on (secret stage 06's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
StartOnSlot16Frame0B4D:
    .a8
    .i8
    lda OBJ_FRAME+16
    cmp #$39
    bne @at0
    lda #$2E
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StoreYHigh0E0C 70:B8BC
; WHAT IT DOES: Stores A as the object's Y high (secret stage 08's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object, A the Y high byte. Exit: all registers and flags kept.
StoreYHigh0E0C:
    .a8
    .i8
    STW_X OBJ_Y, 1
    rts

; @original RasterByScreenSide0EBC 70:B860
; WHAT IT DOES: Raster effect $17 unless the object is left of the screen (Stage 09's overlay).
; HOW: Loads, compares and stores in turn. The sign of OBJ_X is a 16-bit load (N). The lone high-byte store of OBJ_Y and the lone low-byte add and compare of OBJ_Y and OBJ_X in the other routines are the original's byte uses and stay bytes.
; Entry: X object. Exit: X kept; no caller reads a register after it.
RasterByScreenSide0EBC:
    .a8
    .i8
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y                 ; N the word's sign
    sep #$20
    .a8
    bpl @at0
    stz <zRasterEffect
    rts
@at0:
    lda #$17
    sta <zRasterEffect
    rts

; @original CountWord_FG_0EBC 70:B8D5
; WHAT IT DOES: Counts the word OBJ_WORK_F-G on (Stage 09's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
CountWord_FG_0EBC:
    .a8
    .i8
    inc OBJ_WORK_F,x
    bne @at0
    inc OBJ_WORK_G,x
@at0:
    rts

; @original LoopFlagBit00EBC_183 70:B983
; WHAT IT DOES: Sets bit 0 of OBJ_LOOP_FLAGS (Stage 09's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
LoopFlagBit00EBC_183:
    .a8
    .i8
    lda OBJ_LOOP_FLAGS,x
    ora #$01
    sta OBJ_LOOP_FLAGS,x
    rts

; @original LoopFlagBit00EBC_18C 70:B98C
; WHAT IT DOES: Clears bit 0 of OBJ_LOOP_FLAGS (Stage 09's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
LoopFlagBit00EBC_18C:
    .a8
    .i8
    lda OBJ_LOOP_FLAGS,x
    and #$FE
    sta OBJ_LOOP_FLAGS,x
    rts

; @original LowerSlotInY20_0EBD 71:C714
; WHAT IT DOES: Moves the slot in Y 20 dots down, Y low only (Stage 09's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: Y the slot. Exit: X and Y kept; no caller reads another register after it.
LowerSlotInY20_0EBD:
    .a8
    .i8
    LDW_Y OBJ_Y, 0
    clc
    adc #$14
    STW_Y OBJ_Y, 0
    rts

; @original HalveWorkKOnHit101E 71:C87C
; WHAT IT DOES: A hit of 5 or more halves OBJ_WORK_K (Stage 0A's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
HalveWorkKOnHit101E:
    .a8
    .i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    lsr OBJ_WORK_K,x
@at0:
    rts

; @original HitToState5_101E 71:C887
; WHAT IT DOES: Once hit, state 5 (Stage 0A's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
HitToState5_101E:
    .a8
    .i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$05
    sta OBJ_STATE,x
@at0:
    rts

; @original StateOnWhenSlot30Free101F 71:D68F
; WHAT IT DOES: Counts the state on once slot $1E is empty (Stage 0A's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
StateOnWhenSlot30Free101F:
    .a8
    .i8
    lda OBJ_KIND+30
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original Slot18HitIs6Or9_10CC 70:BB50
; WHAT IT DOES: C set while slot $12's hit is 6 or 9 (secret stage 0A's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: nothing. Exit: C the answer; X and Y kept.
Slot18HitIs6Or9_10CC:
    .a8
    .i8
    lda OBJ_HIT_TAKEN+18
    cmp #$06
    beq @at0
    cmp #$09
    beq @at0
    clc
    rts
@at0:
    sec
    rts

; @original TileColumnAdd12D0_264 6B:9A64
; WHAT IT DOES: A tile handler of Stage 0C's overlay: adds the column's byte of $9AFF to zTemp02.
; HOW: Loads, compares and stores in turn.
; Entry: nothing. Exit: A $81, N 1, Z 0; Y the column; C and V from the add; X kept.
; TileColumnAdd12D0_264Steps: a step per column
; @disc load scene 75
; @disc bytes TileColumnAdd12D0_264Steps 6B:9AFF 8
TileColumnAdd12D0_264:
    .a8
    .i8
    ldy <zTemp00
    lda TileColumnAdd12D0_264Steps,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileRowStep12D0_271 6B:9A71
; WHAT IT DOES: A tile handler of Stage 0C's overlay: zTemp02 from the table at $9B07 by row zTemp02 and column zTemp00.
; HOW: Loads, compares and stores in turn.
; Entry: nothing. Exit: A $81, N 1, Z 0; Y the index; C and V from the index add; X kept.
; TileRowStep12D0_271Rows: new rows, 8 to a row
; @disc load scene 75
; @disc bytes TileRowStep12D0_271Rows 6B:9B07 64
TileRowStep12D0_271:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowStep12D0_271Rows,y
    sta <zTemp02
    lda #$81
    rts

; @original TileRowStep12D0_282 6B:9A82
; WHAT IT DOES: A tile handler of Stage 0C's overlay: zTemp02 from the table at $9B47 by row zTemp02 and column zTemp00.
; HOW: Loads, compares and stores in turn.
; Entry: nothing. Exit: A $81, N 1, Z 0; Y the index; C and V from the index add; X kept.
; TileRowStep12D0_282Rows: new rows, 8 to a row
; @disc load scene 75
; @disc bytes TileRowStep12D0_282Rows 6B:9B47 64
TileRowStep12D0_282:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowStep12D0_282Rows,y
    sta <zTemp02
    lda #$81
    rts

; @original TileColumnAdd12D0_2C0 6B:9AC0
; WHAT IT DOES: A tile handler of Stage 0C's overlay: adds the column's byte of $9B87 to zTemp02.
; HOW: Loads, compares and stores in turn.
; Entry: nothing. Exit: A $81, N 1, Z 0; Y the column; C and V from the add; X kept.
; TileColumnAdd12D0_2C0Steps: a step per column
; @disc load scene 75
; @disc bytes TileColumnAdd12D0_2C0Steps 6B:9B87 8
TileColumnAdd12D0_2C0:
    .a8
    .i8
    ldy <zTemp00
    lda TileColumnAdd12D0_2C0Steps,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileRowStep12D0_2CD 6B:9ACD
; WHAT IT DOES: A tile handler of Stage 0C's overlay: zTemp02 from the table at $9B8F by row zTemp02 and column zTemp00.
; HOW: Loads, compares and stores in turn.
; Entry: nothing. Exit: A $81, N 1, Z 0; Y the index; C and V from the index add; X kept.
; TileRowStep12D0_2CDRows: new rows, 8 to a row
; @disc load scene 75
; @disc bytes TileRowStep12D0_2CDRows 6B:9B8F 64
TileRowStep12D0_2CD:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowStep12D0_2CDRows,y
    sta <zTemp02
    lda #$81
    rts

; @original TileRowStep12D0_2DE 6B:9ADE
; WHAT IT DOES: A tile handler of Stage 0C's overlay: zTemp02 from the table at $9BCF by row zTemp02 and column zTemp00.
; HOW: Loads, compares and stores in turn.
; Entry: nothing. Exit: A $81, N 1, Z 0; Y the index; C and V from the index add; X kept.
; TileRowStep12D0_2DERows: new rows, 8 to a row
; @disc load scene 75
; @disc bytes TileRowStep12D0_2DERows 6B:9BCF 64
TileRowStep12D0_2DE:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TileRowStep12D0_2DERows,y
    sta <zTemp02
    lda #$81
    rts

; @original TileRowStep12D0_431 6B:9C31
; WHAT IT DOES: A tile handler of Stage 0C's overlay: zTemp02 from the table at $9C42 by row zTemp02 and column zTemp00.
; HOW: Makes the index, eight times zTemp02 plus zTemp00, in A and runs into TileRowFromIndex12D0.
; Entry: nothing. Exit: A $81, N 1, Z 0; Y the index; C and V from the index add; X kept.
TileRowStep12D0_431:
    .a8
    .i8
    lda <zTemp02
    asl a
    asl a
    asl a
    clc
    adc <zTemp00

; @original TileRowFromIndex12D0 6B:9C39
; WHAT IT DOES: zTemp02 from the table at $9C42 by the index in A, and A $81 (Stage 0C's overlay).
; HOW: TAY, LDA of the table, then runs into TileRowStore12D0.
; Entry: A the index. Exit: A $81, N 1, Z 0; Y the index; X, C and V kept.
; TileRowFromIndex12D0Rows: new rows, 8 to a row
; @disc load scene 75
; @disc bytes TileRowFromIndex12D0Rows 6B:9C42 139
TileRowFromIndex12D0:
    .a8
    .i8
    tay
    lda TileRowFromIndex12D0Rows,y

; @original TileRowStore12D0 6B:9C3D
; WHAT IT DOES: The end of Stage 0C's overlay's tile handlers: A to zTemp02, then A $81.
; HOW: STA, LDA.
; Entry: A the new row. Exit: A $81, N 1, Z 0; X, Y, C and V kept.
TileRowStore12D0:
    .a8
    .i8
    sta <zTemp02
    lda #$81
    rts

; @original WaitThenSubstate12DB_578 70:B578
; WHAT IT DOES: OBJ_WORK_E 64, substate on.
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
WaitThenSubstate12DB_578:
    .a8
    .i8
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
    rts

; @original AddWhileNotAt12DD 71:C0FF
; WHAT IT DOES: Steps OBJ_WORK_I by zTemp01 until it equals zTemp00 (Stage 0C's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
AddWhileNotAt12DD:
    .a8
    .i8
    lda OBJ_WORK_I,x
    cmp <zTemp00
    beq @at0
    lda OBJ_WORK_I,x
    clc
    adc <zTemp01
    sta OBJ_WORK_I,x
@at0:
    rts

; @original SubstateOn12DD 71:C578
; WHAT IT DOES: The substate counted on (Stage 0C's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
SubstateOn12DD:
    .a8
    .i8
    inc OBJ_SUBSTATE,x
    rts

; @original RasterFromLineBF_12DD 71:C5C2
; WHAT IT DOES: Raster effect $0B from line $BF, substate on (Stage 0C's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
RasterFromLineBF_12DD:
    .a8
    .i8
    lda #$0B
    sta <zRasterEffect
    lda #$BF
    sta <zRasterArg
    inc OBJ_SUBSTATE,x
    rts

; @original Slot16FrameIn74To76_12DF 71:D016
; WHAT IT DOES: C set while slot $10's frame is $74 to $76 (Stage 0C's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: nothing. Exit: C the answer; X and Y kept.
Slot16FrameIn74To76_12DF:
    .a8
    .i8
    lda OBJ_FRAME+16
    cmp #$74
    bcc @at0
    cmp #$77
    bcs @at0
    sec
    rts
@at0:
    clc
    rts

; @original StartOnScreen3_13FB 70:B3CA
; WHAT IT DOES: When the scroll reaches screen 3: OBJ_WORK_E 64, substate on (secret stage 0C's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
StartOnScreen3_13FB:
    .a8
    .i8
    lda ScrollXHiScreen
    cmp #$03
    bne @at0
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SubstateByWorkK13FB 70:B5A0
; WHAT IT DOES: Substate 4 while OBJ_WORK_K is set, else the substate on (secret stage 0C's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
SubstateByWorkK13FB:
    .a8
    .i8
    lda OBJ_WORK_K,x
    beq @at0
    lda #$04
    sta OBJ_SUBSTATE,x
    rts
@at0:
    inc OBJ_SUBSTATE,x
    rts

; @original WaitThenSubstate13FC_53A 70:BD3A
; WHAT IT DOES: OBJ_WORK_I 64, substate on.
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
WaitThenSubstate13FC_53A:
    .a8
    .i8
    lda #$40
    sta OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
    rts

; @original WaitThenSubstate13FC_663 70:BE63
; WHAT IT DOES: OBJ_WORK_I 240, substate on.
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
WaitThenSubstate13FC_663:
    .a8
    .i8
    lda #$F0
    sta OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
    rts

; @original CountDown161D_3E3 71:C3E3
; WHAT IT DOES: Counts OBJ_WORK_D; at zero restarts the animation and goes to state 2 (Stage 0E's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
CountDown161D_3E3:
    .a8
    .i8
    dec OBJ_WORK_D,x
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$02
    sta OBJ_STATE,x
@at0:
    rts

; @original Frame5Wait128_16CB 70:B63C
; WHAT IT DOES: OBJ_WORK_D 128, frame 5, substate on (secret stage 0E's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
Frame5Wait128_16CB:
    .a8
    .i8
    lda #$80
    sta OBJ_WORK_D,x
    lda #$05
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
    rts

; @original CountDown18DB_21D 70:B21D
; WHAT IT DOES: Counts OBJ_WORK_E; at zero zRasterStage 4 and the substate on (Stage 10's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
CountDown18DB_21D:
    .a8
    .i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$04
    sta <zRasterStage
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original CountDown18DB_63F 70:B63F
; WHAT IT DOES: Counts OBJ_WORK_E; at zero the substate on (Stage 10's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
CountDown18DB_63F:
    .a8
    .i8
    dec OBJ_WORK_E,x
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LeftOfSlot16_18DD 71:C0C5
; WHAT IT DOES: A 1 when the object's X low is under slot $10's, else 0 (Stage 10's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: A the answer, N 0, Z from it; X kept.
LeftOfSlot16_18DD:
    .a8
    .i8
    LDW_X OBJ_X, 0
    cmp OBJ_X+32
    rol a
    and #$01
    eor #$01
    rts

; @original Raster1A_18DD 71:C165
; WHAT IT DOES: Raster effect $1A, state on (Stage 10's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
Raster1A_18DD:
    .a8
    .i8
    lda #$1A
    sta <zRasterEffect
    inc OBJ_STATE,x
    rts

; @original RasterBack_18DD 71:C16D
; WHAT IT DOES: The raster effect counted down, state on (Stage 10's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
RasterBack_18DD:
    .a8
    .i8
    dec <zRasterEffect
    inc OBJ_STATE,x
    rts

; @original CountDown18DD_1DF 71:C1DF
; WHAT IT DOES: Counts OBJ_WORK_E; at zero the state and the raster effect on (Stage 10's overlay).
; HOW: Loads, compares and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
CountDown18DD_1DF:
    .a8
    .i8
    dec OBJ_WORK_E,x
    bne @at0
    inc OBJ_STATE,x
    inc <zRasterEffect
@at0:
    rts

