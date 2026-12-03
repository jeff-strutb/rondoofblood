; Objects of stages whose overlays are not reached by the stage tables: asm/rondo/object/stage_unreached_c.s converted for the SA-1
; (62 routines). Most are the unreached or little-used programs' copies of the hidden-object start (StartNextUnlessTaken...),
; a few are the object handlers of stage 04 (the slot chain), stage 08 (the swinging angle), stage 0A, and secret stage 0C.
;
; Conventions: snes/game/CONVENTIONS.md (8-bit A, X and Y at entry and exit, D = $3000, DB = this file's bank).
; Calls into other files are CALL / JUMP. A call or jump into the middle of another file's routine is CALL Name_XX (XX the
; hex offset); the names are listed in hw/stage_unreached_c.txt as ENTRY NEEDED.
; Word arrays (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollY) are reached by the macros below: the byte of the slot's word,
; the slot doubled, every register and flag as the original's instruction leaves it.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export DrawScriptBThenClear025A, StartNextUnlessTaken025A, StartNextUnlessTaken032A, StartNextUnlessTaken044A
.export StartNextUnlessTaken051A, StartNextUnlessTaken05CA, StartNextUnlessTaken072A, SetUpSlotChain07DF
.export ShakeAnchorOrSag07DF, LoadRecordInSlotY07DF, StartAheadOfSlot07DF, SwingSlotChain07DF
.export ClearNextUnlessTaken088C, StartListedKind0A9C, ReturnOnly0B4D123, FallToB4ThenOn0B4D
.export StartNextUnlessTaken0BFA, StartNextUnlessTaken0CAA, TurnDownUntilHit0D5C, TurnUpUntilHit0D5C
.export SetInvulnThenSwing0D5C, CountAngleDown0D5C, CountAngleUp0D5C, CountAngleDownTo72_0D5C
.export CountAngleUpTo0E_0D5C, SwingAtAngle0D5C, ApplyVelocityOnly0EBE, StartNextUnlessTaken0F6A
.export StartNextUnlessTaken101A, CircleNearPlayer101E, FallDroppingKind9D101E, StartNextUnlessTaken10CA
.export StartNextUnlessTaken117A, ReturnOnly117F75F, ClearObjectOnly117F760, ReturnOnly117F763
.export StartNextUnlessTaken123B, StartNextUnlessTaken12EA, DrawScript5At13FB155, StartWhenThreeThenDraw13FB
.export PushThenFall13FB, ByState13FB1B2, StartWithTimerA0_13FB, CountThenScript87_13FB
.export CountThenScript88_13FB, FillSaveBytesThenWait13FB, CountThenScript86_13FB, StartThrownByArg13FB
.export FallOrClearBelow13FB, ChaseSlot13_13FC, OrbitSlot13_13FC, ChaseSlot13Again13FC
.export OrbitSlot13X13FD, PuffsThenClear13FD, MaybeStartKind9C13FD, StartNextUnlessTaken143A
.export StartNextUnlessTaken161A, CountWorkHThenClear161B, StartNextUnlessTaken16CA, StartNextUnlessTaken18DA
.export StartNextUnlessTaken1A3B, StartNextUnlessTaken1CFA

; The byte `name`+`off` of the word of the slot in X (the ...Y forms: in Y): the word arrays hold two bytes a slot, so the
; slot is doubled for the access and put back. Every register and flag as the original's instruction leaves it: the load sets
; N and Z from the byte, the stores change nothing.

.segment "CODE"
.a8
.i8

; @original DrawScriptBThenClear025A 70:AB9C
; WHAT IT DOES: Draws tile script 0, item $0B, and clears the object (Stage 00's overlay).
; HOW: DrawTileScript and ClearObject. The pointer table before it ends here.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DrawScriptBThenClear025A:
.a8
.i8
    lda #$0B
    ldy #$00
    CALL VecDrawTileScript
    CALL VecClearObject
    rts

; @original StartNextUnlessTaken025A 70:AD40
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 0
; @disc bytes StartNextUnlessTaken025AFrames 70:AD64 8
StartNextUnlessTaken025A:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken025AFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original StartNextUnlessTaken032A 74:AE12
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartNextUnlessTaken032A:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken032AFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex032A
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts
; The disc's bytes of this program's frame table (74:AE36; a program nothing loads, so written out here).
StartNextUnlessTaken032AFrames:
    .byte $66, $66, $66, $66, $66, $66, $66, $66

; @original StartNextUnlessTaken044A 74:AE46
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartNextUnlessTaken044A:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken044AFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex044A
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts
; The disc's bytes of this program's frame table (74:AE6A; a program nothing loads, so written out here).
StartNextUnlessTaken044AFrames:
    .byte $66, $66, $66, $66, $66, $66, $66, $66

; @original StartNextUnlessTaken051A 70:AE73
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 2
; @disc bytes StartNextUnlessTaken051AFrames 70:AE97 8
StartNextUnlessTaken051A:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken051AFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original StartNextUnlessTaken05CA 70:AD0E
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 19
; @disc bytes StartNextUnlessTaken05CAFrames 70:AD32 8
StartNextUnlessTaken05CA:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken05CAFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original StartNextUnlessTaken072A 70:AD42
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 20
; @disc bytes StartNextUnlessTaken072AFrames 70:AD66 8
StartNextUnlessTaken072A:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken072AFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex072A
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original SetUpSlotChain07DF 71:D579
; WHAT IT DOES: State 1 of ByState07DFD52D. Clears the door-ready byte, steps the state on and starts kind $39
; objects: nine in the slots above its own, each $10 pixels higher than the one before and a pixel right, each
; naming the slot before it in OBJ_WORK_G (the ninth takes frame 2); one in slot $2C naming the ninth; then
; eighteen in slots $2D to $3E, naming the slots a table gives. Then sets OBJ_WORK_E $0A in slots $36 and $2D and
; clears the object's frame (Stage 04's overlay).
; HOW: Two loops of ClearObjectInY, StartObjectAtPlace and LoadRecordInSlotY07DF counted in zTemp04, with the
; height carried in zTemp02-03.
; CONVERSION: The height word zTemp02-03 and the slot's Y word are 16-bit (the copy, and the subtract of $10 stored to both); the X low byte is a byte increment; the table is the disc's. The final RTS is the label ShakeAnchorOrSag07DF branches to (the original's SetUpSlotChain07DF+247).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 4
; The table is indexed by slot ($2D to $3E): its first byte read is at $D6BA, for slot $2D (the original's label is $D68D).
; @disc bytes SetUpSlotChain07DFSlotValues 71:D6BA 18
SetUpSlotChain07DF:
.a8
.i8
    stz HitAttackFlags
    inc OBJ_STATE,x
    stz OBJ_WORK_E,x
    stz OBJ_WORK_I,x
    lda #$C0
    sta OBJ_WORK_F,x
    lda #$A0
    sta OBJ_WORK_H,x
    txa
    sta OBJ_WORK_G,x
    tay
    iny
    lda #$09
    sta <zTemp04
    SLOT2X
    rep #$20
.a16
    lda OBJ_Y,x
    sta <zTemp02
    sep #$20
.a8
    XKEEP
@at0:
    CALL VecClearObjectInY
    lda #$39
    CALL VecStartObjectAtPlace
    jsr LoadRecordInSlotY07DF
    tya
    dec a
    sta OBJ_WORK_G,y
    lda #$10
    sta OBJ_WORK_E,y
    lda #$C0
    sta OBJ_WORK_F,y
    lda #$A0
    sta OBJ_WORK_H,y
    lda OBJ_STATE,x
    sta OBJ_STATE,y
    phx
    tya
    asl a
    tax
    rep #$20
.a16
    sec
    lda <zTemp02
    sbc #$0010
    sta <zTemp02
    sta OBJ_Y,x
    sep #$20
.a8
    inc OBJ_X,x
    plx
    lda #$01
    sta OBJ_FRAME,y
    iny
    dec <zTemp04
    bne @at0
    dey
    lda #$02
    sta OBJ_FRAME,y
    tya
    sta OBJ_WORK_J,x
    ldy #$2C
    CALL VecClearObjectInY
    lda OBJ_WORK_J,x
    sta OBJ_WORK_G,y
    lda #$39
    CALL VecStartObjectAtPlace
    jsr LoadRecordInSlotY07DF
    lda #$0A
    sta OBJ_WORK_E,y
    lda #$A0
    sta OBJ_WORK_H,y
    lda OBJ_STATE,x
    sta OBJ_STATE,y
    lda #$14
    sta OBJ_FRAME,y
    lda #$02
    sta OBJ_WORK_I,y
    iny
    lda #$12
    sta <zTemp04
@at2:
    CALL VecClearObjectInY
    lda #$39
    CALL VecStartObjectAtPlace
    jsr LoadRecordInSlotY07DF
    lda SetUpSlotChain07DFSlotValues-$2D,y
    sta OBJ_WORK_G,y
    lda #$14
    sta OBJ_WORK_E,y
    lda #$00
    sta OBJ_WORK_F,y
    lda #$A0
    sta OBJ_WORK_H,y
    lda OBJ_STATE,x
    sta OBJ_STATE,y
    lda #$09
    cpy #$36
    bcc @at1
    lda #$05
@at1:
    sta OBJ_WORK_K,y
    lda #$03
    sta OBJ_WORK_I,y
    iny
    dec <zTemp04
    bne @at2
    lda #$0A
    sta OBJ_WORK_E+54
    lda #$0A
    sta OBJ_WORK_E+45
    stz OBJ_FRAME,x
SetUpSlotChain07DF_rts:
    rts

; @original ShakeAnchorOrSag07DF 71:D671
; WHAT IT DOES: State 3 of ByState07DFD52D. With OBJ_WORK_I 3 puts the Y low byte at the Y speed high byte less the
; byte at $3E23. Otherwise, only in the slot OBJ_WORK_G names and while OBJ_WORK_H is not 0, counts OBJ_WORK_H down
; and sets $3E23 to a random 0 to 7 (to 1 on the last count), then sets the Y low bytes of slots $51, 0 and $4C by
; that amount (half of it for $4C) (Stage 04's overlay).
; HOW: Compares, DEC, NextRandom, subtracts through zTemp00.
; CONVERSION: The word arrays by a byte at a time; ScrollYHi-5 ($3E23) is byte 3 of ScrollYLo, the low byte of the word ScrollY+6.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ShakeAnchorOrSag07DF:
.a8
.i8
    lda OBJ_WORK_I,x
    cmp #$03
    bne @at0
    txa
    asl a
    tay
    lda OBJ_VY+1,y
    sec
    sbc ScrollY+6               ; the original's ScrollYHi-5, $3E23: byte 3 of ScrollYLo
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_Y,y
    rts
@at0:
    txa
    cmp OBJ_WORK_G,x
    bne SetUpSlotChain07DF_rts  ; the original's SetUpSlotChain07DF+247
    lda OBJ_WORK_H,x
    beq SetUpSlotChain07DF_rts
    dec OBJ_WORK_H,x
    beq @at1
    CALL VecNextRandom
    and #$07
@at1:
    sta ScrollY+6               ; ScrollYHi-5
    sta <zTemp00
    lda OBJ_VY+163              ; OBJ_VY_HI of slot $51
    sec
    sbc <zTemp00
    sta OBJ_Y+162               ; OBJ_Y_LO of slot $51
    lda #$AA
    sec
    sbc <zTemp00
    sta OBJ_Y                   ; OBJ_Y_LO of slot 0
    lsr <zTemp00
    lda OBJ_VY+153              ; OBJ_VY_HI of slot $4C
    sec
    sbc <zTemp00
    sta OBJ_Y+152               ; OBJ_Y_LO of slot $4C
    rts

; @original LoadRecordInSlotY07DF 71:D6CC
; WHAT IT DOES: Loads the object record of the slot in Y, keeping X and Y (Stage 04's overlay).
; HOW: PHX, TYA, TAX, PHY around LoadObjectRecord.
; Entry: X the object, Y the slot to load. Exit: X and Y kept (pulled).
LoadRecordInSlotY07DF:
.a8
.i8
    phx
    tya
    tax
    phy
    CALL VecLoadObjectRecord
    ply
    plx
    rts

; @original StartAheadOfSlot07DF 71:D6D6
; WHAT IT DOES: With A the object's slot, starts a kind $39 object in the slot before it, sets that one's X low
; byte $18 less than the object's, takes 1 off its X high byte, sets its Y low byte $30 less than the object's,
; loads its record, and gives it OBJ_WORK_H 0, the object's state, frame $15 and OBJ_WORK_I 4 (Stage 04's overlay).
; HOW: DEC A, TAY, ClearObjectInY, StartObjectAtPlace, byte subtracts without borrow into the high bytes,
; LoadRecordInSlotY07DF.
; CONVERSION: The final RTS is the label SwingSlotChain07DF branches to (the original's StartAheadOfSlot07DF+58).
; Entry: X the object, A its slot number. Exit: X kept; no caller reads more (it ends an object's handler).
StartAheadOfSlot07DF:
.a8
.i8
    dec a
    tay
    CALL VecClearObjectInY
    lda #$39
    CALL VecStartObjectAtPlace
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_X,y
    YKEEP
    sec
    sbc #$18
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
    sta OBJ_X,x
    XKEEP
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
    lda OBJ_X+1,x
    XKEEP
    dec a
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
    sta OBJ_X+1,x
    XKEEP
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_Y,y
    YKEEP
    sec
    sbc #$30
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
    sta OBJ_Y,x
    XKEEP
    jsr LoadRecordInSlotY07DF
    lda #$00
    sta OBJ_WORK_H,y
    lda OBJ_STATE,x
    sta OBJ_STATE,y
    lda #$15
    sta OBJ_FRAME,y
    lda #$04
    sta OBJ_WORK_I,y
StartAheadOfSlot07DF_rts:
    rts

; @original SwingSlotChain07DF 71:D711
; WHAT IT DOES: State 2 of ByState07DFD52D, by OBJ_WORK_I. 1 does nothing. With OBJ_WORK_H not 0, counts it down
; and at 0, in the slot OBJ_WORK_G names, runs StartAheadOfSlot07DF. Otherwise 4 adds 4 to the angle OBJ_WORK_F and
; moves $40/256 along it, then moves again with an X speed of $0090 only. Any other swings about the slot
; OBJ_WORK_G names: with OBJ_WORK_I 2 it first sets the angle $E0; it puts itself at that slot's place and moves by
; OBJ_WORK_E whole pixels at the angle, stores its Y low byte in the Y speed high byte and counts the angle down;
; on reaching $7F it steps the state on, and with OBJ_WORK_I 0 clears the frame and, in the slot OBJ_WORK_G names,
; clears the frames of slots $2C to $30 and $36 to $39, sets OBJ_WORK_H $18, keeps the Y low bytes of slots $4C and
; $51 and writes two strips of 16 tile map words. With OBJ_WORK_I 3 it moves at half the angle; at the angle $C0 or
; $40 it steps the state on and, in slot $36, starts the object in slot $50, and at another angle that is a
; multiple of 16, not 0, raises OBJ_WORK_K; its frame is OBJ_WORK_K on the first screen, else 0 (Stage 04's
; overlay).
; HOW: Branches on Y, SetVelocityFromAngle, ApplyVelocity, CopyObjectPlace through PHX/PLY, two VRAM loops of 16
; bytes from a table with ST2 $73 as the high byte.
; CONVERSION: The two video loops at its end (two strips of 16 tile map words) are split off as SwingSlotChain07DFWriteStrips (hw/stage_unreached_c.txt); the branch to StartAheadOfSlot07DF is a BNE over a JMP. The write strips call leaves X as the video half leaves it (the original ends the handler there).
; 16-bit: OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 4
; The 32 low tile bytes of the two strips; read by the video half (SwingSlotChain07DFWriteStrips), kept here as the disc has them.
; @disc bytes SwingSlotChain07DFTiles 71:D845 32
SwingSlotChain07DF:
.a8
.i8
    ldy OBJ_WORK_I,x
    cpy #$01
    beq StartAheadOfSlot07DF_rts
    lda OBJ_WORK_H,x
    beq @at0
    dec OBJ_WORK_H,x
    bne StartAheadOfSlot07DF_rts
    txa
    cmp OBJ_WORK_G,x
    bne @not_anchor
    jmp StartAheadOfSlot07DF
@not_anchor:
    rts
@at0:
    cpy #$04
    bne @at1
    lda #$40
    sta <zTemp00
    stz <zTemp01
    lda OBJ_WORK_F,x
    clc
    adc #$04
    sta OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda #$90
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX,y
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
    stz OBJ_VX+1,x
    XKEEP
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
.a8
    JUMP VecApplyVelocity
@at1:
    cpy #$02
    bne @at2
    lda #$E0
    sta OBJ_WORK_F,x
@at2:
    stz <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_F,x
    cpy #$03
    bne @at3
    cmp #$C0
    beq @at4
    cmp #$40
    bne @at5
@at4:
    inc OBJ_STATE,x
    cpx #$36
    bne @at6
    phx
    ldy #$50
    CALL VecClearObjectInY
    lda #$39
    ldx #$2C
    CALL VecStartObjectAtPlace
    ldx #$50
    CALL VecLoadObjectRecord
    plx
    lda OBJ_STATE,x
    sta OBJ_STATE+80
    lda #$17
    sta OBJ_FRAME+80
    lda #$03
    sta OBJ_WORK_I+80
    lda OBJ_Y+160               ; OBJ_Y_LO of slot $50
    sta OBJ_VY+161              ; OBJ_VY_HI of slot $50
    bra @at6
@at5:
    tay
    beq @at6
    and #$0F
    bne @at6
    inc OBJ_WORK_K,x
@at6:
    stz OBJ_FRAME,x
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne @at7
    lda OBJ_WORK_K,x
    sta OBJ_FRAME,x
@at7:
    lda OBJ_WORK_F,x
    pha
    asl a
    pla
    ror a
@at3:
    CALL VecSetVelocityFromAngle
    phx
    ply
    lda OBJ_WORK_G,x
    tax
    CALL VecCopyObjectPlace
    tya
    tax
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VY+1,y
    dec OBJ_WORK_F,x
    lda OBJ_WORK_F,x
    cmp #$7F
    bne @at8
    inc OBJ_STATE,x
    lda OBJ_WORK_I,x
    bne @at8
    stz OBJ_FRAME,x
    txa
    cmp OBJ_WORK_G,x
    bne @at8
    lda #$00
    ldy #$03
@at9:
    sta OBJ_FRAME+45,y
    sta OBJ_FRAME+54,y
    dey
    bpl @at9
    stz OBJ_FRAME+44
    lda #$18
    sta OBJ_WORK_H,x
    lda OBJ_Y+152               ; OBJ_Y_LO of slot $4C
    sta OBJ_VY+153              ; OBJ_VY_HI of slot $4C
    lda OBJ_Y+162               ; OBJ_Y_LO of slot $51
    sta OBJ_VY+163              ; OBJ_VY_HI of slot $51
    CALL SwingSlotChain07DFWriteStrips
@at8:
    rts

; @original ClearNextUnlessTaken088C 70:BE7C
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot. In any other state does nothing. The StartNextUnlessTaken
; of this program starts nothing.
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex at $A855, an AND with zField91, ClearObjectInY.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 21
; @disc bytes ClearNextUnlessTaken088CFrames 70:BE9D 8
ClearNextUnlessTaken088C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda ClearNextUnlessTaken088CFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
@at0:
    rts

; @original StartListedKind0A9C 70:BA10
; WHAT IT DOES: Starts one of eight kinds a table lists, chosen at random, by StartKindInYGuarded0A9C (Stage 06's
; overlay).
; HOW: NextRandom AND 7 indexes the table with Y kept, then a branch.
; CONVERSION: The original's BRA into StartKindInYGuarded0A9C (a routine of another file) is JUMP.
; Entry: X the object, Y the slot to start in. Exit: as StartKindInYGuarded0A9C.
; @disc load stage 6
; @disc bytes StartListedKind0A9CKinds 70:BA4C 8
StartListedKind0A9C:
.a8
.i8
    CALL VecNextRandom
    and #$07
    phy
    tay
    lda StartListedKind0A9CKinds,y
    ply
    JUMP StartKindInYGuarded0A9C

; @original ReturnOnly0B4D123 71:C123
; WHAT IT DOES: Returns (Secret stage 06's overlay).
; HOW: RTS.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
ReturnOnly0B4D123:
.a8
.i8
    rts

; @original FallToB4ThenOn0B4D 71:C124
; WHAT IT DOES: Falls without a limit and moves; once the Y low byte is $B4 or more, holds it at $B4, sets
; OBJ_WORK_D $C0 and steps the state on (Secret stage 06's overlay).
; HOW: ApplyGravityUnlimited, ApplyVelocity, a compare.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallToB4ThenOn0B4D:
.a8
.i8
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp #$B4
    bcc @at0
    lda #$B4
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_Y,y
    lda #$C0
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StartNextUnlessTaken0BFA 70:AEE4
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 7
; @disc bytes StartNextUnlessTaken0BFAFrames 70:AF08 8
StartNextUnlessTaken0BFA:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken0BFAFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original StartNextUnlessTaken0CAA 70:AD4A
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 24
; @disc bytes StartNextUnlessTaken0CAAFrames 70:AD6E 8
StartNextUnlessTaken0CAA:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken0CAAFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original TurnDownUntilHit0D5C 70:BE46
; WHAT IT DOES: Adds -$180 to the angle word OBJ_WORK_E:L; when hit, goes back a state and runs
; SetInvulnThenSwing0D5C, else SwingAtAngle0D5C (Stage 08's overlay).
; HOW: A 16-bit add and a test of OBJ_HIT_TAKEN. The table before StartAndAnimate0D5C and after it names these
; states.
; CONVERSION: Converted instruction for instruction; a BEQ out of reach of SwingAtAngle0D5C is a BEQ to a JMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
TurnDownUntilHit0D5C:
.a8
.i8
    lda #$80
    clc
    adc OBJ_WORK_L,x
    sta OBJ_WORK_L,x
    lda #$FE
    adc OBJ_WORK_E,x
    sta OBJ_WORK_E,x
    lda OBJ_HIT_TAKEN,x
    beq @swing
    dec OBJ_STATE,x
    bra SetInvulnThenSwing0D5C
@swing:
    jmp SwingAtAngle0D5C

; @original TurnUpUntilHit0D5C 70:BE61
; WHAT IT DOES: Adds $180 to the angle word OBJ_WORK_E:L; when hit, steps the state on and runs
; SetInvulnThenSwing0D5C, else SwingAtAngle0D5C (Stage 08's overlay).
; HOW: A 16-bit add and a test of OBJ_HIT_TAKEN; falls into the piece.
; CONVERSION: A 16-bit add and a test of OBJ_HIT_TAKEN. The original falls into SetInvulnThenSwing0D5C; here the hit case branches to it and the other jumps to SwingAtAngle0D5C.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
TurnUpUntilHit0D5C:
.a8
.i8
    lda #$80
    clc
    adc OBJ_WORK_L,x
    sta OBJ_WORK_L,x
    lda #$01
    adc OBJ_WORK_E,x
    sta OBJ_WORK_E,x
    lda OBJ_HIT_TAKEN,x
    beq @swing
    inc OBJ_STATE,x
    bra SetInvulnThenSwing0D5C
@swing:
    jmp SwingAtAngle0D5C

; @original SetInvulnThenSwing0D5C 70:BE7A
; WHAT IT DOES: Sets the invulnerability timer $10 and runs SwingAtAngle0D5C (Stage 08's overlay).
; HOW: A store and a jump.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SetInvulnThenSwing0D5C:
.a8
.i8
    lda #$10
    sta OBJ_INVULN_TIMER,x
    jmp SwingAtAngle0D5C

; @original CountAngleDown0D5C 70:BE82
; WHAT IT DOES: Counts the angle OBJ_WORK_E down, twice in slot $24 and up; at 0 goes back a state; then
; SwingAtAngle0D5C (Stage 08's overlay).
; HOW: DEC and CPX.
; CONVERSION: The branches to SwingAtAngle0D5C meet at one JMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountAngleDown0D5C:
.a8
.i8
    dec OBJ_WORK_E,x
    cpx #$24
    bcc @at0
    dec OBJ_WORK_E,x
@at0:
    lda OBJ_WORK_E,x
    bne @swing
    dec OBJ_STATE,x
@swing:
    jmp SwingAtAngle0D5C

; @original CountAngleUp0D5C 70:BE96
; WHAT IT DOES: Counts the angle OBJ_WORK_E up. Below slot $24, at 0 steps the state on; from slot $24 counts twice
; and does not test. Then SwingAtAngle0D5C (Stage 08's overlay).
; HOW: INC and CPX.
; CONVERSION: The branches to SwingAtAngle0D5C meet at one JMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountAngleUp0D5C:
.a8
.i8
    inc OBJ_WORK_E,x
    cpx #$24
    bcc @at0
    inc OBJ_WORK_E,x
    bra @swing
@at0:
    lda OBJ_WORK_E,x
    bne @swing
    inc OBJ_STATE,x
@swing:
    jmp SwingAtAngle0D5C

; @original CountAngleDownTo72_0D5C 70:BEAC
; WHAT IT DOES: Counts the angle OBJ_WORK_E down; on reaching $71 puts it back to $72 and goes back a state; then
; SwingAtAngle0D5C (Stage 08's overlay).
; HOW: DEC, a compare, INC.
; CONVERSION: The branches to SwingAtAngle0D5C meet at one JMP. The RTS after it is the label SwingAtAngle0D5C branches to (the original's CountAngleDownTo72_0D5C+18).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountAngleDownTo72_0D5C:
.a8
.i8
    dec OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    cmp #$71
    bne @swing
    inc OBJ_WORK_E,x
    dec OBJ_STATE,x
@swing:
    jmp SwingAtAngle0D5C
CountAngleDownTo72_0D5C_rts:
    rts

; @original CountAngleUpTo0E_0D5C 70:BEBF
; WHAT IT DOES: Counts the angle OBJ_WORK_E up; on reaching $0F puts it back to $0E and steps the state on; falls
; into SwingAtAngle0D5C (Stage 08's overlay).
; HOW: INC, a compare, DEC.
; CONVERSION: INC, a compare, DEC; falls into SwingAtAngle0D5C as the original.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountAngleUpTo0E_0D5C:
.a8
.i8
    inc OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    cmp #$0F
    bne SwingAtAngle0D5C
    dec OBJ_WORK_E,x
    inc OBJ_STATE,x

; @original SwingAtAngle0D5C 70:BECF
; WHAT IT DOES: Does nothing while OBJ_WORK_D is 0. Raises OBJ_WORK_K by one to at most $0F and takes the vector of
; that length times 256 at the angle OBJ_WORK_E (with OBJ_START_ARG 0 its X part cut to three quarters), moves from
; the place of slot OBJ_WORK_F by it, and leaves its own movement as its speed; with OBJ_WORK_D 2, when the player
; touches a box $18 by $1E, marks a push with that X speed (Stage 08's overlay).
; HOW: SetVelocityFromAngle, shifts, the old place kept in OBJ_WORK_G-J, CopyObjectPlace and SXY, ApplyVelocity,
; 16-bit subtracts, ContactWithPlayer.
; CONVERSION: The X speed word's two shifts (ASL, ROR, ROR) are one 16-bit shift (CMP #$8000 sets C from bit 15); the position differences are 16-bit subtracts of the 8.8 values built from the pixel byte and the fraction (XBA), stored to OBJ_VX/OBJ_VY; the rest by byte.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SwingAtAngle0D5C:
.a8
.i8
    lda OBJ_WORK_D,x
    beq CountAngleDownTo72_0D5C_rts
    lda OBJ_WORK_K,x
    cmp #$0F
    beq @at0
    inc OBJ_WORK_K,x
@at0:
    sta <zTemp01
    stz <zTemp00
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    lda OBJ_START_ARG,x
    bne @at1
    txa                         ; Y twice the slot for the X speed word
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VX,y                ; OBJ_VX / 2 (arithmetic): the original's ASL of the high byte, then ROR, ROR
    cmp #$8000
    ror a
    sta OBJ_VX,y
    sta <zTemp00                ; zTemp00-01 the half
    cmp #$8000
    ror a                       ; a quarter
    sta OBJ_VX,y
    clc
    adc <zTemp00                ; three quarters
    sta OBJ_VX,y
    sep #$20
.a8
@at1:
    txa
    asl a
    tay
    lda OBJ_Y,y
    sta OBJ_WORK_J,x
    lda OBJ_Y_FRAC,x
    sta OBJ_WORK_I,x
    txa
    asl a
    tay
    lda OBJ_X,y
    sta OBJ_WORK_H,x
    lda OBJ_X_FRAC,x
    sta OBJ_WORK_G,x
    txa
    tay
    lda OBJ_WORK_F,x
    tax
    CALL VecCopyObjectPlace
    SXY_KEEP
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_WORK_H,x
    xba
    lda OBJ_WORK_G,x
    rep #$20
.a16
    pha
    sep #$20
.a8
    lda OBJ_X,y
    xba
    lda OBJ_X_FRAC,x
    rep #$20
.a16
    sec
    sbc 1,s
    sta OBJ_VX,y
    pla
    sep #$20
.a8
    lda OBJ_WORK_J,x
    xba
    lda OBJ_WORK_I,x
    rep #$20
.a16
    pha
    sep #$20
.a8
    lda OBJ_Y,y
    xba
    lda OBJ_Y_FRAC,x
    rep #$20
.a16
    sec
    sbc 1,s
    sta OBJ_VY,y
    pla
    sep #$20
.a8
    lda OBJ_WORK_D,x
    cmp #$02
    bne @at2
    lda #$18
    sta <zTemp08
    lda #$1E
    sta <zTemp09
    CALL ContactWithPlayer
    bcc @at2
    lda <zPlayerPush
    ora #$10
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
@at2:
    rts

; @original ApplyVelocityOnly0EBE 71:CE0E
; WHAT IT DOES: Moves the object. It follows a jump to the same place (Stage 09's overlay).
; HOW: JMP ApplyVelocity.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ApplyVelocityOnly0EBE:
.a8
.i8
    JUMP VecApplyVelocity

; @original StartNextUnlessTaken0F6A 70:AC6A
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 26
; @disc bytes StartNextUnlessTaken0F6AFrames 70:AC8E 8
StartNextUnlessTaken0F6A:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken0F6AFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original StartNextUnlessTaken101A 70:AEC4
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 10
; @disc bytes StartNextUnlessTaken101AFrames 70:AEE8 8
StartNextUnlessTaken101A:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken101AFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original CircleNearPlayer101E 71:CED0
; WHAT IT DOES: Faces by the side of the player and animates; every $30 to $6F frames picks one of eight points
; about the player (OBJ_WORK_I), moves at angle OBJ_WORK_F with speed OBJ_WORK_G-H, turns the angle two steps
; toward the point, and speeds up by $18/256 to $1C0 while within 4 of the point's angle, else slows by $10/256 to
; $E0 (Stage 0A's overlay).
; HOW: StepObjectFrames with the list at $CFC8, NextRandom, SetVelocityFromAngle, ApplyVelocity, AngleToPoint,
; TurnAngleToward, 16-bit adds and subtracts.
; CONVERSION: The frame list is a table of this file (its native address into zTemp10-11 for the frame stepper); slot 0's position bytes are the words OBJ_X, OBJ_Y read a byte at a time.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 10
; @disc bytes CircleNearPlayer101EPoints 71:CFA8 32
; @disc bytes CircleNearPlayer101EList 71:CFC8 11
CircleNearPlayer101E:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
.a16
    lda #.loword(CircleNearPlayer101EList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_J,x
    bne @at0
    CALL VecNextRandom
    and #$3F
    clc
    adc #$30
    sta OBJ_WORK_J,x
    CALL VecNextRandom
    and #$07
    sta OBJ_WORK_I,x
@at0:
    dec OBJ_WORK_J,x
    lda OBJ_WORK_G,x
    xba
    lda OBJ_WORK_H,x
    rep #$20
.a16
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_I,x
    asl a
    asl a
    tay
    rep #$20
.a16
    clc
    lda OBJ_X                   ; slot 0
    adc CircleNearPlayer101EPoints,y
    sta <zTemp08
    clc
    lda OBJ_Y
    adc CircleNearPlayer101EPoints+2,y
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
    bcs @at1
    lda OBJ_WORK_G,x
    cmp #$01
    bcc @at2
    lda OBJ_WORK_H,x
    cmp #$C0
    bcc @at2
    lda #$01
    sta OBJ_WORK_G,x
    lda #$C0
    sta OBJ_WORK_H,x
    rts
@at2:
    lda OBJ_WORK_H,x
    clc
    adc #$18
    sta OBJ_WORK_H,x
    lda OBJ_WORK_G,x
    adc #$00
    sta OBJ_WORK_G,x
    rts
@at1:
    lda OBJ_WORK_G,x
    bne @at3
    lda OBJ_WORK_H,x
    cmp #$E0
    bcs @at3
    lda #$E0
    sta OBJ_WORK_H,x
    rts
@at3:
    lda OBJ_WORK_H,x
    sec
    sbc #$10
    sta OBJ_WORK_H,x
    lda OBJ_WORK_G,x
    sbc #$00
    sta OBJ_WORK_G,x
    rts

; @original FallDroppingKind9D101E 71:CFD3
; WHAT IT DOES: Falls; clears itself once a screen below (Y high byte 1), else, while OBJ_WORK_E is a multiple of
; 8, starts a kind $9D object at its place in a free slot from $30 (Stage 0A's overlay).
; HOW: ApplyGravity, ApplyVelocityY, FindFreeSlotFrom30, StartObjectAtPlace.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallDroppingKind9D101E:
.a8
.i8
    CALL VecApplyGravity
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$01
    bne @at0
    JUMP VecClearObject
@at0:
    lda OBJ_WORK_E,x
    and #$07
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$9D
    CALL VecStartObjectAtPlace
@at1:
    rts

; @original StartNextUnlessTaken10CA 70:ADA1
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 27
; @disc bytes StartNextUnlessTaken10CAFrames 70:ADC5 8
StartNextUnlessTaken10CA:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken10CAFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original StartNextUnlessTaken117A 70:AF20
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 11
; @disc bytes StartNextUnlessTaken117AFrames 70:AF44 8
StartNextUnlessTaken117A:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken117AFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original ReturnOnly117F75F 71:D75F
; WHAT IT DOES: Returns (Stage 0B's overlay).
; HOW: RTS.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
ReturnOnly117F75F:
.a8
.i8
    rts

; @original ClearObjectOnly117F760 71:D760
; WHAT IT DOES: Clears the object (Stage 0B's overlay).
; HOW: JMP ClearObject.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ClearObjectOnly117F760:
.a8
.i8
    JUMP VecClearObject

; @original ReturnOnly117F763 71:D763
; WHAT IT DOES: Returns (Stage 0B's overlay).
; HOW: RTS.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
ReturnOnly117F763:
.a8
.i8
    rts

; @original StartNextUnlessTaken123B 74:B044
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartNextUnlessTaken123B:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken123BFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex123B
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts
; The disc's bytes of this program's frame table (74:B068; a program nothing loads, so written out here).
StartNextUnlessTaken123BFrames:
    .byte $66, $66, $66, $66, $66, $66, $66, $66

; @original StartNextUnlessTaken12EA 74:AD07
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 12
; @disc bytes StartNextUnlessTaken12EAFrames 74:AD2B 8
StartNextUnlessTaken12EA:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken12EAFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex12EA
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original DrawScript5At13FB155 70:B155
; WHAT IT DOES: Loads the record and draws tile script 0, item 5: state 0 of JumpByStateTable13FB13D (Secret stage
; 0C's overlay).
; HOW: LoadObjectRecord, DrawTileScript.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load scene 5 0 76 78
DrawScript5At13FB155:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original StartWhenThreeThenDraw13FB 70:B15F
; WHAT IT DOES: State 1 of JumpByStateTable13FB13D. Once the scroll is on screen 3 or later (ScrollXHiScreen), sets
; slot 0's OBJ_WORK_E 3, PlayerStartPose 2 and slot 0's OBJ_WORK_F 0, and tests the player against a box $10 by
; $26; once the state of slot $50 is 3 or more, draws tile script 0, item 6, records the object's event and steps
; the state on (Secret stage 0C's overlay).
; HOW: Compares, ContactWithPlayer at $AA35, DrawTileScript, RecordObjectEvent.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartWhenThreeThenDraw13FB:
.a8
.i8
    lda ScrollXHiScreen
    cmp #$03
    bcc @at0
    lda #$03
    sta OBJ_WORK_E
    lda #$02
    sta PlayerStartPose
    stz OBJ_WORK_F
    lda #$10
    sta <zTemp08
    lda #$26
    sta <zTemp09
    CALL ContactWithPlayer
    lda OBJ_STATE+80
    cmp #$03
    bcc @at0
    lda #$06
    ldy #$00
    CALL VecDrawTileScript
    CALL VecRecordObjectEvent
    inc OBJ_STATE,x
@at0:
    rts

; @original PushThenFall13FB 70:B192
; WHAT IT DOES: State 2 of JumpByStateTable13FB13D: tests the player against a box $10 by $26, adds $10/256 to the
; Y speed and moves down by it (Secret stage 0C's overlay).
; HOW: ContactWithPlayer at $AA35, a 16-bit add, ApplyVelocityY.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PushThenFall13FB:
.a8
.i8
    lda #$10
    sta <zTemp08
    lda #$26
    sta <zTemp09
    CALL ContactWithPlayer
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
    rts

; @original ByState13FB1B2 70:B1B2
; WHAT IT DOES: Runs the routine the table after it gives for the state: StartWithTimerA0_13FB,
; CountThenScript87_13FB, CountThenScript88_13FB, FillSaveBytesThenWait13FB, CountThenScript86_13FB (Secret stage
; 0C's overlay).
; HOW: A jump table through zTemp00-01.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: as the routine it goes to.
; @disc load scene 5 0 76 78
; @disc code ByState13FB1B2States 70:B1C4 5
ByState13FB1B2:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ByState13FB1B2States,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original StartWithTimerA0_13FB 70:B1CE
; WHAT IT DOES: Loads the record and sets OBJ_WORK_D $A0 (Secret stage 0C's overlay).
; HOW: LoadObjectRecord.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartWithTimerA0_13FB:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$A0
    sta OBJ_WORK_D,x
    rts

; @original CountThenScript87_13FB 70:B1D7
; WHAT IT DOES: Counts OBJ_WORK_D down; at 0 starts script $87 in slot 5, sets OBJ_WORK_D $B4 and steps the state
; on (Secret stage 0C's overlay).
; HOW: DEC, StartScriptSlotKind1 with X kept.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountThenScript87_13FB:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    phx
    lda #$87
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    lda #$B4
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; @original CountThenScript88_13FB 70:B1EE
; WHAT IT DOES: Counts OBJ_WORK_D down; at 0 starts script $88 in slot 5 and the sole script 0 in slot 3, clears
; slot $10 and starts there the kind a table gives for zField92, and steps the state on (Secret stage 0C's
; overlay).
; HOW: DEC, StartScriptSlotKind1, StartSoleScriptSlot, ClearObjectInY, a table read, StartObjectAtPlace.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load scene 5 0 76 78
; @disc bytes CountThenScript88_13FBKinds 70:B215 6
CountThenScript88_13FB:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    phx
    lda #$88
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$00
    ldx #$03
    CALL VecStartSoleScriptSlot
    plx
    ldy #$10
    CALL VecClearObjectInY
    phx
    ldx <zField92
    lda CountThenScript88_13FBKinds,x
    plx
    CALL VecStartObjectAtPlace
    inc OBJ_STATE,x
@at0:
    rts

; @original FillSaveBytesThenWait13FB 70:B21B
; WHAT IT DOES: Writes 1 to SaveBuffer+$2C to +$33 (bytes of the backup file in RAM with no names of their own);
; once slot $10 is empty sets OBJ_WORK_D $50 and steps the state on (Secret stage 0C's overlay).
; HOW: A loop, a test of the kind.
; CONVERSION: The loop counts in X (long addressing has no Y index), the object slot saved around it.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FillSaveBytesThenWait13FB:
.a8
.i8
    phx                         ; the object kept; X runs the loop (the save buffer is in BW-RAM bank $42: long, X-indexed)
    ldx #$2C
    lda #$01
@at0:
    sta f:SaveBuffer,x
    inx
    cpx #$34
    bcc @at0
    plx
    ldy #$34                    ; Y as the original's loop leaves it
    lda OBJ_KIND+16
    bne @at1
    lda #$50
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at1:
    rts

; @original CountThenScript86_13FB 70:B235
; WHAT IT DOES: Counts OBJ_WORK_D down; at 0 starts script $86 in slot 5, sets OBJ_WORK_D $60 and state 1 (Secret
; stage 0C's overlay).
; HOW: DEC, StartScriptSlotKind1 with X kept.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountThenScript86_13FB:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    phx
    lda #$86
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    lda #$60
    sta OBJ_WORK_D,x
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original StartThrownByArg13FB 70:B24E
; @stop B27A
; WHAT IT DOES: In state 0 loads the record, takes frame $17 and the speeds a table gives for OBJ_WORK_D; later
; runs FallOrClearBelow13FB (Secret stage 0C's overlay).
; HOW: LoadObjectRecord, a four-byte table read, a branch past the table.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load scene 5 0 76 78
; @disc bytes StartThrownByArg13FBSpeeds 70:B27A 64
StartThrownByArg13FB:
.a8
.i8
    lda OBJ_STATE,x
    bne FallOrClearBelow13FB
    CALL VecLoadObjectRecord
    lda #$17
    sta OBJ_FRAME,x
    lda OBJ_WORK_D,x
    asl a
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda StartThrownByArg13FBSpeeds,y
    sta OBJ_VX,x
    lda StartThrownByArg13FBSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    rts

; @original FallOrClearBelow13FB 70:B2BA
; WHAT IT DOES: Clears the object once its Y high byte is positive and not 0; otherwise falls without a limit and
; moves (Secret stage 0C's overlay).
; HOW: BEQ and BMI, ApplyGravityUnlimited, ApplyVelocity.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallOrClearBelow13FB:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    beq @at0
    bmi @at0
    JUMP VecClearObject
@at0:
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original ChaseSlot13_13FC 70:BE6C
; WHAT IT DOES: Animates, moves at angle OBJ_WORK_D with speed OBJ_WORK_E-F, turns toward slot $13 by up to 8 steps
; and speeds up (SpeedUpOnTarget13FC, limit 2, steps 8). Counts OBJ_WORK_I down; when that reaches 0, or when the
; object is within 3 pixels of slot $13 both ways, turns its hit box on at 2, restarts the animation and steps the
; substate on (Secret stage 0C's overlay). It runs in two places.
; HOW: StepObjectFrames with the list at $BAF7, SetVelocityFromAngle, ApplyVelocity, AngleToPoint, TurnAngleToward,
; a call, 16-bit window tests. A phase table names both copies.
; CONVERSION: The window tests of the two position differences are 16-bit (the difference plus 3 under 7); the call into the middle of HomeAroundSlot16_13FC is CALL HomeAroundSlot16_13FC_at51 (listed in hw/stage_unreached_c.txt).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load scene 5 0 76 78
; @disc bytes ChaseSlot13List 70:BAF7 17

ChaseSlot13_13FC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(ChaseSlot13List)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_E,x
    xba
    lda OBJ_WORK_F,x
    rep #$20
.a16
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda #$02
    sta WorkByteA
    lda #$08
    sta WorkByteB
    lda #$08
    sta StreamStepLo
    rep #$20
.a16
    lda OBJ_X+38                ; slot $13
    sta <zTemp08
    lda OBJ_Y+38
    sta <zTemp0A
    sep #$20
.a8
    CALL VecAngleToPoint
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$F8
    sta OBJ_WORK_D,x
    CALL HomeAroundSlot16_13FC_at51
    dec OBJ_WORK_I,x
    beq @at0
    txa                         ; Y twice the slot for the position words
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    sec
    sbc OBJ_X+38
    clc
    adc #$0003
    sta <zTemp00
    cmp #$0007
    sep #$20
.a8
    bcs @at1
    rep #$20
.a16
    lda OBJ_Y,y
    sec
    sbc OBJ_Y+38
    clc
    adc #$0003
    sta <zTemp00
    cmp #$0007
    sep #$20
.a8
    bcs @at1
@at0:
    lda #$02
    sta OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original OrbitSlot13_13FC 70:BF22
; WHAT IT DOES: Animates; while slot $13 holds an object, puts itself at that slot's place and moves out from it by
; that slot's speed OBJ_WORK_H-G (X halved) at its OBJ_WORK_F angle turned by a table's offset for OBJ_START_ARG;
; once the slot is empty turns its hit box off, restarts the animation and goes to state 2, substate 0 (Secret
; stage 0C's overlay).
; HOW: StepObjectFrames with the list at $BF70, CopyObjectPlaceBack, SetVelocityFromAngle, ApplyVelocity.
; CONVERSION: The frame list and the angle offsets are tables of this file; the X speed word's halving is one 16-bit shift.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load scene 5 0 76 78
; @disc bytes OrbitSlot13_13FCOffsets 70:BF6E 2
; @disc bytes OrbitSlot13_13FCList 70:BF70 9
OrbitSlot13_13FC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(OrbitSlot13_13FCList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    ldy #$13
    lda OBJ_KIND,y
    beq @at0
    CALL VecCopyObjectPlaceBack
    lda OBJ_WORK_G+19
    xba
    lda OBJ_WORK_H+19
    rep #$20
.a16
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_F+19
    ldy OBJ_START_ARG,x
    clc
    adc OrbitSlot13_13FCOffsets,y
    CALL VecSetVelocityFromAngle
    txa                         ; Y twice the slot for the X speed word
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VX,y                ; halved (arithmetic): the original's ASL, ROR, ROR
    cmp #$8000
    ror a
    sta OBJ_VX,y
    sep #$20
.a8
    CALL VecApplyVelocity
    rts
@at0:
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original ChaseSlot13Again13FC 70:BFA5
; WHAT IT DOES: The second copy of ChaseSlot13_13FC, the same bytes; it crosses into sector $13FD (Secret stage
; 0C's overlay).
; HOW: As ChaseSlot13_13FC.
; CONVERSION: As ChaseSlot13_13FC (the same list, ChaseSlot13List).
; 16-bit: zTemp10, zTemp00, OBJ_X, zTemp08, OBJ_Y, zTemp0A as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ChaseSlot13Again13FC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(ChaseSlot13List)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_E,x
    xba
    lda OBJ_WORK_F,x
    rep #$20
.a16
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda #$02
    sta WorkByteA
    lda #$08
    sta WorkByteB
    lda #$08
    sta StreamStepLo
    rep #$20
.a16
    lda OBJ_X+38                ; slot $13
    sta <zTemp08
    lda OBJ_Y+38
    sta <zTemp0A
    sep #$20
.a8
    CALL VecAngleToPoint
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$F8
    sta OBJ_WORK_D,x
    CALL HomeAroundSlot16_13FC_at51
    dec OBJ_WORK_I,x
    beq @at0
    txa                         ; Y twice the slot for the position words
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    sec
    sbc OBJ_X+38
    clc
    adc #$0003
    sta <zTemp00
    cmp #$0007
    sep #$20
.a8
    bcs @at1
    rep #$20
.a16
    lda OBJ_Y,y
    sec
    sbc OBJ_Y+38
    clc
    adc #$0003
    sta <zTemp00
    cmp #$0007
    sep #$20
.a8
    bcs @at1
@at0:
    lda #$02
    sta OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original OrbitSlot13X13FD 71:C05B
; WHAT IT DOES: Animates the list OBJ_START_ARG picks; while slot $13 holds an object, puts itself at its place and
; moves out across by that slot's speed at its angle turned by a table's offset; once the slot is empty turns its
; hit box off, sets Y low $BC, restarts the animation, sets bit 4 of the sprite attribute and OBJ_WORK_I $60 and
; steps the substate on (Secret stage 0C's overlay).
; HOW: A word table of lists, StepObjectFrames, CopyObjectPlaceBack, SetVelocityFromAngle, ApplyVelocityX, the
; offset table of OrbitSlot13_13FC.
; CONVERSION: The word table of lists is a pointer table of this file (to its four lists); the angle offsets are this file's copy of the table OrbitSlot13_13FC reads.
; 16-bit: zTemp10, zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load scene 5 0 76 78
; @disc bytes OrbitSlot13X13FDOffsets 70:BF6E 2
; @disc ptrs OrbitSlot13X13FDLists 71:C0B1 4
; @disc bytes OrbitSlot13X13FDList0 71:C0B9 15
; @disc bytes OrbitSlot13X13FDList1 71:C0C8 15
; @disc bytes OrbitSlot13X13FDList2 71:C0D7 9
; @disc bytes OrbitSlot13X13FDList3 71:C0E0 9
OrbitSlot13X13FD:
.a8
.i8
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
.a16
    lda OrbitSlot13X13FDLists,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    ldy #$13
    lda OBJ_KIND,y
    beq @at0
    CALL VecCopyObjectPlaceBack
    lda OBJ_WORK_G+19
    xba
    lda OBJ_WORK_H+19
    rep #$20
.a16
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_F+19
    ldy OBJ_START_ARG,x
    clc
    adc OrbitSlot13X13FDOffsets,y
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocityX
    rts
@at0:
    stz OBJ_HITBOX_ON,x
    lda #$BC
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_Y,y
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_SPRITE_ATTR,x
    ora #$10
    sta OBJ_SPRITE_ATTR,x
    lda #$60
    sta OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
    rts

; @original PuffsThenClear13FD 71:C0E9
; WHAT IT DOES: Animates, runs MaybeStartKind9C13FD, counts OBJ_WORK_I down and clears the object at 0 (Secret
; stage 0C's overlay).
; HOW: StepObjectFrames with the list at $BAF7, a call, DEC.
; CONVERSION: The list at $BAF7 is ChaseSlot13List.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PuffsThenClear13FD:
.a8
.i8
    rep #$20
.a16
    lda #.loword(ChaseSlot13List)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    jsr MaybeStartKind9C13FD
    dec OBJ_WORK_I,x
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original MaybeStartKind9C13FD 71:C100
; WHAT IT DOES: One time in eight, with a free slot from $20, plays sound $13 and starts a kind $9C object there at
; the object's place with Y low $B0 (Secret stage 0C's overlay).
; HOW: NextRandom, FindFreeSlotFrom20, SoundCommand, StartObjectAtPlace.
; Entry: X the object. Exit: X kept; no caller reads more.
MaybeStartKind9C13FD:
.a8
.i8
    CALL VecNextRandom
    and #$07
    bne @at0
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$13
    CALL VecSoundCommand
    lda #$9C
    CALL VecStartObjectAtPlace
    lda #$B0
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
    sta OBJ_Y,x
    XKEEP
@at0:
    rts

; @original StartNextUnlessTaken143A 74:AD37
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartNextUnlessTaken143A:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken143AFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex143A
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts
; The disc's bytes of this program's frame table (74:AD5B; a program nothing loads, so written out here).
StartNextUnlessTaken143AFrames:
    .byte $66, $66, $66, $66, $66, $66, $66, $66

; @original StartNextUnlessTaken161A 70:AF50
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 14
; @disc bytes StartNextUnlessTaken161AFrames 70:AF74 8
StartNextUnlessTaken161A:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken161AFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original CountWorkHThenClear161B 70:B738
; WHAT IT DOES: Counts OBJ_WORK_H down and clears the object at 0 (Stage 0E's overlay).
; HOW: DEC, a jump.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountWorkHThenClear161B:
.a8
.i8
    dec OBJ_WORK_H,x
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original StartNextUnlessTaken16CA 70:AD2A
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load scene 5 0 82 84
; @disc bytes StartNextUnlessTaken16CAFrames 70:AD4E 8
StartNextUnlessTaken16CA:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken16CAFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original StartNextUnlessTaken18DA 70:AD32
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
; @disc load stage 16
; @disc bytes StartNextUnlessTaken18DAFrames 70:AD56 8
StartNextUnlessTaken18DA:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken18DAFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original StartNextUnlessTaken1A3B 74:B72C
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartNextUnlessTaken1A3B:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken1A3BFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex1A3B
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts
; The disc's bytes of this program's frame table (74:B750; a program nothing loads, so written out here).
StartNextUnlessTaken1A3BFrames:
    .byte $66, $66, $66, $66, $66, $66, $66, $66

; @original StartNextUnlessTaken1CFA 74:AFFC
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartNextUnlessTaken1CFA:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartNextUnlessTaken1CFAFrames,y
    sta OBJ_FRAME,x
    CALL BitMaskFromIndex1CFA
    sta <zTemp00
    and <zField91
    bne @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
@at0:
    rts
; The disc's bytes of this program's frame table (74:B020; a program nothing loads, so written out here).
StartNextUnlessTaken1CFAFrames:
    .byte $66, $66, $66, $66, $66, $66, $66, $66
