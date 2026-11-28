; @routine 025A:39C DrawScriptBThenClear025A
; @run 70:AB9C
; WHAT IT DOES: Draws tile script 0, item $0B, and clears the object (Stage 00's overlay).
; HOW: DrawTileScript and ClearObject. The pointer table before it ends here.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
DrawScriptBThenClear025A:
    lda #$0B
    cly
    jsr VecDrawTileScript
    jsr VecClearObject
    rts

; @routine 025A:540 StartNextUnlessTaken025A
; @run 70:AD40
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken025AFrames = $AD64 ; the frame for each OBJ_START_ARG
StartNextUnlessTaken025A:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken025A_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken025AFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken025A_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken025A_at0:
    rts

; @routine 032A:612 StartNextUnlessTaken032A
; @run 74:AE12
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken032AFrames = $AE36 ; the frame for each OBJ_START_ARG
StartNextUnlessTaken032A:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken032A_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken032AFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex032A
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken032A_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken032A_at0:
    rts

; @routine 044A:646 StartNextUnlessTaken044A
; @run 74:AE46
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken044AFrames = $AE6A ; the frame for each OBJ_START_ARG
StartNextUnlessTaken044A:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken044A_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken044AFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex044A
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken044A_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken044A_at0:
    rts

; @routine 051A:673 StartNextUnlessTaken051A
; @run 70:AE73
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken051AFrames = $AE97 ; the frame for each OBJ_START_ARG
StartNextUnlessTaken051A:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken051A_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken051AFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken051A_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken051A_at0:
    rts

; @routine 05CA:50E StartNextUnlessTaken05CA
; @run 70:AD0E
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken05CAFrames = $AD32 ; the frame for each OBJ_START_ARG
StartNextUnlessTaken05CA:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken05CA_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken05CAFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken05CA_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken05CA_at0:
    rts

; @routine 072A:542 StartNextUnlessTaken072A
; @run 70:AD42
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken072AFrames = $AD66 ; the frame for each OBJ_START_ARG
StartNextUnlessTaken072A:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken072A_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken072AFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex072A
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken072A_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken072A_at0:
    rts

; @routine 07DF:579 SetUpSlotChain07DF
; @run 71:D579
; WHAT IT DOES: State 1 of ByState07DFD52D. Clears the door-ready byte, steps the state on and starts kind $39
; objects: nine in the slots above its own, each $10 pixels higher than the one before and a pixel right, each
; naming the slot before it in OBJ_WORK_G (the ninth takes frame 2); one in slot $2C naming the ninth; then
; eighteen in slots $2D to $3E, naming the slots a table gives. Then sets OBJ_WORK_E $0A in slots $36 and $2D and
; clears the object's frame (Stage 04's overlay).
; HOW: Two loops of ClearObjectInY, StartObjectAtPlace and LoadRecordInSlotY07DF counted in zTemp04, with the
; height carried in zTemp02-03.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
SetUpSlotChain07DFSlotValues = $D68D ; OBJ_WORK_G by slot number: the first byte read is at $D6BA, for slot $2D
SetUpSlotChain07DF:
    stz a:HitAttackFlags
    inc a:OBJ_STATE,x
    stz a:OBJ_WORK_E,x
    stz a:OBJ_WORK_I,x
    lda #$C0
    sta a:OBJ_WORK_F,x
    lda #$A0
    sta a:OBJ_WORK_H,x
    txa
    sta a:OBJ_WORK_G,x
    tay
    iny
    lda #$09
    sta z:zTemp04
    lda a:OBJ_Y_LO,x
    sta z:zTemp02
    lda a:OBJ_Y_HI,x
    sta z:zTemp03
SetUpSlotChain07DF_at0:
    jsr VecClearObjectInY
    lda #$39
    jsr VecStartObjectAtPlace
    jsr LoadRecordInSlotY07DF
    tya
    dec a
    sta a:OBJ_WORK_G,y
    lda #$10
    sta a:OBJ_WORK_E,y
    lda #$C0
    sta a:OBJ_WORK_F,y
    lda #$A0
    sta a:OBJ_WORK_H,y
    lda a:OBJ_STATE,x
    sta a:OBJ_STATE,y
    lda z:zTemp02
    sec
    sbc #$10
    sta z:zTemp02
    sta a:OBJ_Y_LO,y
    lda z:zTemp03
    sbc #$00
    sta z:zTemp03
    sta a:OBJ_Y_HI,y
    lda a:OBJ_X_LO,y
    inc a
    sta a:OBJ_X_LO,y
    lda #$01
    sta a:OBJ_FRAME,y
    iny
    dec z:zTemp04
    bne SetUpSlotChain07DF_at0
    dey
    lda #$02
    sta a:OBJ_FRAME,y
    tya
    sta a:OBJ_WORK_J,x
    ldy #$2C
    jsr VecClearObjectInY
    lda a:OBJ_WORK_J,x
    sta a:OBJ_WORK_G,y
    lda #$39
    jsr VecStartObjectAtPlace
    jsr LoadRecordInSlotY07DF
    lda #$0A
    sta a:OBJ_WORK_E,y
    lda #$A0
    sta a:OBJ_WORK_H,y
    lda a:OBJ_STATE,x
    sta a:OBJ_STATE,y
    lda #$14
    sta a:OBJ_FRAME,y
    lda #$02
    sta a:OBJ_WORK_I,y
    iny
    lda #$12
    sta z:zTemp04
SetUpSlotChain07DF_at2:
    jsr VecClearObjectInY
    lda #$39
    jsr VecStartObjectAtPlace
    jsr LoadRecordInSlotY07DF
    lda a:SetUpSlotChain07DFSlotValues,y
    sta a:OBJ_WORK_G,y
    lda #$14
    sta a:OBJ_WORK_E,y
    lda #$00
    sta a:OBJ_WORK_F,y
    lda #$A0
    sta a:OBJ_WORK_H,y
    lda a:OBJ_STATE,x
    sta a:OBJ_STATE,y
    lda #$09
    cpy #$36
    bcc SetUpSlotChain07DF_at1
    lda #$05
SetUpSlotChain07DF_at1:
    sta a:OBJ_WORK_K,y
    lda #$03
    sta a:OBJ_WORK_I,y
    iny
    dec z:zTemp04
    bne SetUpSlotChain07DF_at2
    lda #$0A
    sta a:OBJ_WORK_E+54
    lda #$0A
    sta a:OBJ_WORK_E+45
    stz a:OBJ_FRAME,x
    rts

; @routine 07DF:671 ShakeAnchorOrSag07DF
; @run 71:D671
; WHAT IT DOES: State 3 of ByState07DFD52D. With OBJ_WORK_I 3 puts the Y low byte at the Y speed high byte less the
; byte at $3E23. Otherwise, only in the slot OBJ_WORK_G names and while OBJ_WORK_H is not 0, counts OBJ_WORK_H down
; and sets $3E23 to a random 0 to 7 (to 1 on the last count), then sets the Y low bytes of slots $51, 0 and $4C by
; that amount (half of it for $4C) (Stage 04's overlay).
; HOW: Compares, DEC, NextRandom, subtracts through zTemp00.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
ShakeAnchorOrSag07DF:
    lda a:OBJ_WORK_I,x
    cmp #$03
    bne ShakeAnchorOrSag07DF_at0
    lda a:OBJ_VY_HI,x
    sec
    sbc a:ScrollYHi-5
    sta a:OBJ_Y_LO,x
    rts
ShakeAnchorOrSag07DF_at0:
    txa
    cmp a:OBJ_WORK_G,x
    bne SetUpSlotChain07DF+247
    lda a:OBJ_WORK_H,x
    beq SetUpSlotChain07DF+247
    dec a:OBJ_WORK_H,x
    beq ShakeAnchorOrSag07DF_at1
    jsr VecNextRandom
    and #$07
ShakeAnchorOrSag07DF_at1:
    sta a:ScrollYHi-5
    sta z:zTemp00
    lda a:OBJ_VY_HI+81
    sec
    sbc z:zTemp00
    sta a:OBJ_Y_LO+81
    lda #$AA
    sec
    sbc z:zTemp00
    sta a:OBJ_Y_LO
    lsr z:zTemp00
    lda a:OBJ_VY_HI+76
    sec
    sbc z:zTemp00
    sta a:OBJ_Y_LO+76
    rts

; @routine 07DF:6CC LoadRecordInSlotY07DF
; @run 71:D6CC
; WHAT IT DOES: Loads the object record of the slot in Y, keeping X and Y (Stage 04's overlay).
; HOW: PHX, TYA, TAX, PHY around LoadObjectRecord.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
LoadRecordInSlotY07DF:
    phx
    tya
    tax
    phy
    jsr VecLoadObjectRecord
    ply
    plx
    rts

; @routine 07DF:6D6 StartAheadOfSlot07DF
; @run 71:D6D6
; WHAT IT DOES: With A the object's slot, starts a kind $39 object in the slot before it, sets that one's X low
; byte $18 less than the object's, takes 1 off its X high byte, sets its Y low byte $30 less than the object's,
; loads its record, and gives it OBJ_WORK_H 0, the object's state, frame $15 and OBJ_WORK_I 4 (Stage 04's overlay).
; HOW: DEC A, TAY, ClearObjectInY, StartObjectAtPlace, byte subtracts without borrow into the high bytes,
; LoadRecordInSlotY07DF.
; WAITS: no.
; Entry: X as the caller set it; A as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as
; its last instruction or call left them.
StartAheadOfSlot07DF:
    dec a
    tay
    jsr VecClearObjectInY
    lda #$39
    jsr VecStartObjectAtPlace
    lda a:OBJ_X_LO,x
    sec
    sbc #$18
    sta a:OBJ_X_LO,y
    lda a:OBJ_X_HI,y
    dec a
    sta a:OBJ_X_HI,y
    lda a:OBJ_Y_LO,x
    sec
    sbc #$30
    sta a:OBJ_Y_LO,y
    bsr LoadRecordInSlotY07DF
    lda #$00
    sta a:OBJ_WORK_H,y
    lda a:OBJ_STATE,x
    sta a:OBJ_STATE,y
    lda #$15
    sta a:OBJ_FRAME,y
    lda #$04
    sta a:OBJ_WORK_I,y
    rts

; @routine 07DF:711 SwingSlotChain07DF
; @run 71:D711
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
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
SwingSlotChain07DFTiles = $D845 ; the low tile bytes of the two strips
SwingSlotChain07DF:
    ldy a:OBJ_WORK_I,x
    cpy #$01
    beq StartAheadOfSlot07DF+58
    lda a:OBJ_WORK_H,x
    beq SwingSlotChain07DF_at0
    dec a:OBJ_WORK_H,x
    bne StartAheadOfSlot07DF+58
    txa
    cmp a:OBJ_WORK_G,x
    beq StartAheadOfSlot07DF
    rts
SwingSlotChain07DF_at0:
    cpy #$04
    bne SwingSlotChain07DF_at1
    lda #$40
    sta z:zTemp00
    stz z:zTemp01
    lda a:OBJ_WORK_F,x
    clc
    adc #$04
    sta a:OBJ_WORK_F,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda #$90
    sta a:OBJ_VX_LO,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_LO,x
    stz a:OBJ_VY_HI,x
    jmp VecApplyVelocity
SwingSlotChain07DF_at1:
    cpy #$02
    bne SwingSlotChain07DF_at2
    lda #$E0
    sta a:OBJ_WORK_F,x
SwingSlotChain07DF_at2:
    stz z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    lda a:OBJ_WORK_F,x
    cpy #$03
    bne SwingSlotChain07DF_at3
    cmp #$C0
    beq SwingSlotChain07DF_at4
    cmp #$40
    bne SwingSlotChain07DF_at5
SwingSlotChain07DF_at4:
    inc a:OBJ_STATE,x
    cpx #$36
    bne SwingSlotChain07DF_at6
    phx
    ldy #$50
    jsr VecClearObjectInY
    lda #$39
    ldx #$2C
    jsr VecStartObjectAtPlace
    ldx #$50
    jsr VecLoadObjectRecord
    plx
    lda a:OBJ_STATE,x
    sta a:OBJ_STATE+80
    lda #$17
    sta a:OBJ_FRAME+80
    lda #$03
    sta a:OBJ_WORK_I+80
    lda a:OBJ_Y_LO+80
    sta a:OBJ_VY_HI+80
    bra SwingSlotChain07DF_at6
SwingSlotChain07DF_at5:
    tay
    beq SwingSlotChain07DF_at6
    and #$0F
    bne SwingSlotChain07DF_at6
    inc a:OBJ_WORK_K,x
SwingSlotChain07DF_at6:
    stz a:OBJ_FRAME,x
    lda a:OBJ_X_HI,x
    bne SwingSlotChain07DF_at7
    lda a:OBJ_WORK_K,x
    sta a:OBJ_FRAME,x
SwingSlotChain07DF_at7:
    lda a:OBJ_WORK_F,x
    pha
    asl a
    pla
    ror a
SwingSlotChain07DF_at3:
    jsr VecSetVelocityFromAngle
    phx
    ply
    lda a:OBJ_WORK_G,x
    tax
    jsr VecCopyObjectPlace
    tya
    tax
    jsr VecApplyVelocity
    lda a:OBJ_Y_LO,x
    sta a:OBJ_VY_HI,x
    dec a:OBJ_WORK_F,x
    lda a:OBJ_WORK_F,x
    cmp #$7F
    bne SwingSlotChain07DF_at8
    inc a:OBJ_STATE,x
    lda a:OBJ_WORK_I,x
    bne SwingSlotChain07DF_at8
    stz a:OBJ_FRAME,x
    txa
    cmp a:OBJ_WORK_G,x
    bne SwingSlotChain07DF_at8
    cla
    ldy #$03
SwingSlotChain07DF_at9:
    sta a:OBJ_FRAME+45,y
    sta a:OBJ_FRAME+54,y
    dey
    bpl SwingSlotChain07DF_at9
    stz a:OBJ_FRAME+44
    lda #$18
    sta a:OBJ_WORK_H,x
    lda a:OBJ_Y_LO+76
    sta a:OBJ_VY_HI+76
    lda a:OBJ_Y_LO+81
    sta a:OBJ_VY_HI+81
    jsr VecSelectVramWriteAddress
    st1 #$2C
    st2 #$06
    jsr VecSelectVramData
    clx
SwingSlotChain07DF_at10:
    lda a:SwingSlotChain07DFTiles,x
    sta a:VDC_DATA_LO
    st2 #$73
    inx
    cpx #$10
    bne SwingSlotChain07DF_at10
    jsr VecSelectVramWriteAddress
    st1 #$6C
    st2 #$06
    jsr VecSelectVramData
SwingSlotChain07DF_at11:
    lda a:SwingSlotChain07DFTiles,x
    sta a:VDC_DATA_LO
    st2 #$73
    inx
    cpx #$20
    bne SwingSlotChain07DF_at11
SwingSlotChain07DF_at8:
    rts

; @routine 088C:67C ClearNextUnlessTaken088C
; @run 70:BE7C
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot. In any other state does nothing. The StartNextUnlessTaken
; of this program starts nothing.
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex at $A855, an AND with zField91, ClearObjectInY.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
ClearNextUnlessTaken088CFrames = $BE9D ; the frame for each OBJ_START_ARG
ClearNextUnlessTaken088C:
    lda a:OBJ_STATE,x
    bne ClearNextUnlessTaken088C_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:ClearNextUnlessTaken088CFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex
    sta z:zTemp00
    and z:zField91
    bne ClearNextUnlessTaken088C_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
ClearNextUnlessTaken088C_at0:
    rts

; @routine 0A9C:210 StartListedKind0A9C
; @run 70:BA10
; WHAT IT DOES: Starts one of eight kinds a table lists, chosen at random, by StartKindInYGuarded0A9C (Stage 06's
; overlay).
; HOW: NextRandom AND 7 indexes the table with Y kept, then a branch.
; WAITS: no.
; Entry: Y as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
StartListedKind0A9CKinds = $BA4C ; the eight kinds
StartListedKind0A9C:
    jsr VecNextRandom
    and #$07
    phy
    tay
    lda a:StartListedKind0A9CKinds,y
    ply
    bra StartKindInYGuarded0A9C

; @routine 0B4D:123 ReturnOnly0B4D123
; @run 71:C123
; WHAT IT DOES: Returns (Secret stage 06's overlay).
; HOW: RTS.
; WAITS: no.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
ReturnOnly0B4D123:
    rts

; @routine 0B4D:124 FallToB4ThenOn0B4D
; @run 71:C124
; WHAT IT DOES: Falls without a limit and moves; once the Y low byte is $B4 or more, holds it at $B4, sets
; OBJ_WORK_D $C0 and steps the state on (Secret stage 06's overlay).
; HOW: ApplyGravityUnlimited, ApplyVelocity, a compare.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FallToB4ThenOn0B4D:
    jsr VecApplyGravityUnlimited
    jsr VecApplyVelocity
    lda a:OBJ_Y_LO,x
    cmp #$B4
    bcc FallToB4ThenOn0B4D_at0
    lda #$B4
    sta a:OBJ_Y_LO,x
    lda #$C0
    sta a:OBJ_WORK_D,x
    inc a:OBJ_STATE,x
FallToB4ThenOn0B4D_at0:
    rts

; @routine 0BFA:6E4 StartNextUnlessTaken0BFA
; @run 70:AEE4
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken0BFAFrames = $AF08 ; the frame for each OBJ_START_ARG
StartNextUnlessTaken0BFA:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken0BFA_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken0BFAFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken0BFA_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken0BFA_at0:
    rts

; @routine 0CAA:54A StartNextUnlessTaken0CAA
; @run 70:AD4A
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken0CAAFrames = $AD6E ; the frame for each OBJ_START_ARG
StartNextUnlessTaken0CAA:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken0CAA_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken0CAAFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken0CAA_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken0CAA_at0:
    rts

; @routine 0D5C:646 TurnDownUntilHit0D5C
; @run 70:BE46
; WHAT IT DOES: Adds -$180 to the angle word OBJ_WORK_E:L; when hit, goes back a state and runs
; SetInvulnThenSwing0D5C, else SwingAtAngle0D5C (Stage 08's overlay).
; HOW: A 16-bit add and a test of OBJ_HIT_TAKEN. The table before StartAndAnimate0D5C and after it names these
; states.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
TurnDownUntilHit0D5C:
    lda #$80
    clc
    adc a:OBJ_WORK_L,x
    sta a:OBJ_WORK_L,x
    lda #$FE
    adc a:OBJ_WORK_E,x
    sta a:OBJ_WORK_E,x
    lda a:OBJ_HIT_TAKEN,x
    beq SwingAtAngle0D5C
    dec a:OBJ_STATE,x
    bra SetInvulnThenSwing0D5C

; @routine 0D5C:661 TurnUpUntilHit0D5C
; @run 70:BE61
; WHAT IT DOES: Adds $180 to the angle word OBJ_WORK_E:L; when hit, steps the state on and runs
; SetInvulnThenSwing0D5C, else SwingAtAngle0D5C (Stage 08's overlay).
; HOW: A 16-bit add and a test of OBJ_HIT_TAKEN; falls into the piece.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
TurnUpUntilHit0D5C:
    lda #$80
    clc
    adc a:OBJ_WORK_L,x
    sta a:OBJ_WORK_L,x
    lda #$01
    adc a:OBJ_WORK_E,x
    sta a:OBJ_WORK_E,x
    lda a:OBJ_HIT_TAKEN,x
    beq SwingAtAngle0D5C
    inc a:OBJ_STATE,x

; @routine 0D5C:67A SetInvulnThenSwing0D5C
; @run 70:BE7A
; WHAT IT DOES: Sets the invulnerability timer $10 and runs SwingAtAngle0D5C (Stage 08's overlay).
; HOW: A store and a jump.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
SetInvulnThenSwing0D5C:
    lda #$10
    sta a:OBJ_INVULN_TIMER,x
    jmp SwingAtAngle0D5C

; @routine 0D5C:682 CountAngleDown0D5C
; @run 70:BE82
; WHAT IT DOES: Counts the angle OBJ_WORK_E down, twice in slot $24 and up; at 0 goes back a state; then
; SwingAtAngle0D5C (Stage 08's overlay).
; HOW: DEC and CPX.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CountAngleDown0D5C:
    dec a:OBJ_WORK_E,x
    cpx #$24
    bcc CountAngleDown0D5C_at0
    dec a:OBJ_WORK_E,x
CountAngleDown0D5C_at0:
    lda a:OBJ_WORK_E,x
    bne SwingAtAngle0D5C
    dec a:OBJ_STATE,x
    bra SwingAtAngle0D5C

; @routine 0D5C:696 CountAngleUp0D5C
; @run 70:BE96
; WHAT IT DOES: Counts the angle OBJ_WORK_E up. Below slot $24, at 0 steps the state on; from slot $24 counts twice
; and does not test. Then SwingAtAngle0D5C (Stage 08's overlay).
; HOW: INC and CPX.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CountAngleUp0D5C:
    inc a:OBJ_WORK_E,x
    cpx #$24
    bcc CountAngleUp0D5C_at0
    inc a:OBJ_WORK_E,x
    bra SwingAtAngle0D5C
CountAngleUp0D5C_at0:
    lda a:OBJ_WORK_E,x
    bne SwingAtAngle0D5C
    inc a:OBJ_STATE,x
    bra SwingAtAngle0D5C

; @routine 0D5C:6AC CountAngleDownTo72_0D5C
; @run 70:BEAC
; WHAT IT DOES: Counts the angle OBJ_WORK_E down; on reaching $71 puts it back to $72 and goes back a state; then
; SwingAtAngle0D5C (Stage 08's overlay).
; HOW: DEC, a compare, INC.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CountAngleDownTo72_0D5C:
    dec a:OBJ_WORK_E,x
    lda a:OBJ_WORK_E,x
    cmp #$71
    bne SwingAtAngle0D5C
    inc a:OBJ_WORK_E,x
    dec a:OBJ_STATE,x
    bra SwingAtAngle0D5C
    rts

; @routine 0D5C:6BF CountAngleUpTo0E_0D5C
; @run 70:BEBF
; WHAT IT DOES: Counts the angle OBJ_WORK_E up; on reaching $0F puts it back to $0E and steps the state on; falls
; into SwingAtAngle0D5C (Stage 08's overlay).
; HOW: INC, a compare, DEC.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CountAngleUpTo0E_0D5C:
    inc a:OBJ_WORK_E,x
    lda a:OBJ_WORK_E,x
    cmp #$0F
    bne SwingAtAngle0D5C
    dec a:OBJ_WORK_E,x
    inc a:OBJ_STATE,x

; @routine 0D5C:6CF SwingAtAngle0D5C
; @run 70:BECF
; WHAT IT DOES: Does nothing while OBJ_WORK_D is 0. Raises OBJ_WORK_K by one to at most $0F and takes the vector of
; that length times 256 at the angle OBJ_WORK_E (with OBJ_START_ARG 0 its X part cut to three quarters), moves from
; the place of slot OBJ_WORK_F by it, and leaves its own movement as its speed; with OBJ_WORK_D 2, when the player
; touches a box $18 by $1E, marks a push with that X speed (Stage 08's overlay).
; HOW: SetVelocityFromAngle, shifts, the old place kept in OBJ_WORK_G-J, CopyObjectPlace and SXY, ApplyVelocity,
; 16-bit subtracts, ContactWithPlayer.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
SwingAtAngle0D5C:
    lda a:OBJ_WORK_D,x
    beq CountAngleDownTo72_0D5C+18
    lda a:OBJ_WORK_K,x
    cmp #$0F
    beq SwingAtAngle0D5C_at0
    inc a:OBJ_WORK_K,x
SwingAtAngle0D5C_at0:
    sta z:zTemp01
    stz z:zTemp00
    lda a:OBJ_WORK_E,x
    jsr VecSetVelocityFromAngle
    lda a:OBJ_START_ARG,x
    bne SwingAtAngle0D5C_at1
    lda a:OBJ_VX_HI,x
    asl a
    ror a:OBJ_VX_HI,x
    ror a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,x
    sta z:zTemp01
    lda a:OBJ_VX_LO,x
    sta z:zTemp00
    lda a:OBJ_VX_HI,x
    asl a
    ror a:OBJ_VX_HI,x
    ror a:OBJ_VX_LO,x
    lda a:OBJ_VX_LO,x
    clc
    adc z:zTemp00
    sta a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,x
    adc z:zTemp01
    sta a:OBJ_VX_HI,x
SwingAtAngle0D5C_at1:
    lda a:OBJ_Y_LO,x
    sta a:OBJ_WORK_J,x
    lda a:OBJ_Y_FRAC,x
    sta a:OBJ_WORK_I,x
    lda a:OBJ_X_LO,x
    sta a:OBJ_WORK_H,x
    lda a:OBJ_X_FRAC,x
    sta a:OBJ_WORK_G,x
    txa
    tay
    lda a:OBJ_WORK_F,x
    tax
    jsr VecCopyObjectPlace
    sxy
    jsr VecApplyVelocity
    lda a:OBJ_X_FRAC,x
    sec
    sbc a:OBJ_WORK_G,x
    sta a:OBJ_VX_LO,x
    lda a:OBJ_X_LO,x
    sbc a:OBJ_WORK_H,x
    sta a:OBJ_VX_HI,x
    lda a:OBJ_Y_FRAC,x
    sec
    sbc a:OBJ_WORK_I,x
    sta a:OBJ_VY_LO,x
    lda a:OBJ_Y_LO,x
    sbc a:OBJ_WORK_J,x
    sta a:OBJ_VY_HI,x
    lda a:OBJ_WORK_D,x
    cmp #$02
    bne SwingAtAngle0D5C_at2
    lda #$18
    sta z:zTemp08
    lda #$1E
    sta z:zTemp09
    jsr ContactWithPlayer
    bcc SwingAtAngle0D5C_at2
    lda z:zPlayerPush
    ora #$10
    sta z:zPlayerPush
    lda a:OBJ_VX_HI,x
    sta z:zPushXHi
    lda a:OBJ_VX_LO,x
    sta z:zPushXLo
SwingAtAngle0D5C_at2:
    rts

; @routine 0EBE:60E ApplyVelocityOnly0EBE
; @run 71:CE0E
; WHAT IT DOES: Moves the object. It follows a jump to the same place (Stage 09's overlay).
; HOW: JMP ApplyVelocity.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
ApplyVelocityOnly0EBE:
    jmp VecApplyVelocity

; @routine 0F6A:46A StartNextUnlessTaken0F6A
; @run 70:AC6A
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken0F6AFrames = $AC8E ; the frame for each OBJ_START_ARG
StartNextUnlessTaken0F6A:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken0F6A_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken0F6AFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken0F6A_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken0F6A_at0:
    rts

; @routine 101A:6C4 StartNextUnlessTaken101A
; @run 70:AEC4
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken101AFrames = $AEE8 ; the frame for each OBJ_START_ARG
StartNextUnlessTaken101A:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken101A_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken101AFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken101A_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken101A_at0:
    rts

; @routine 101E:6D0 CircleNearPlayer101E
; @run 71:CED0
; WHAT IT DOES: Faces by the side of the player and animates; every $30 to $6F frames picks one of eight points
; about the player (OBJ_WORK_I), moves at angle OBJ_WORK_F with speed OBJ_WORK_G-H, turns the angle two steps
; toward the point, and speeds up by $18/256 to $1C0 while within 4 of the point's angle, else slows by $10/256 to
; $E0 (Stage 0A's overlay).
; HOW: StepObjectFrames with the list at $CFC8, NextRandom, SetVelocityFromAngle, ApplyVelocity, AngleToPoint,
; TurnAngleToward, 16-bit adds and subtracts.
; WAITS: no.
; Entry: X the object; A as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
CircleNearPlayer101EPoints = $CFA8 ; eight points about the player: an X word and a Y word each
CircleNearPlayer101E:
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    lda #$C8
    sta z:zTemp10
    lda #$CF
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_WORK_J,x
    bne CircleNearPlayer101E_at0
    jsr VecNextRandom
    and #$3F
    clc
    adc #$30
    sta a:OBJ_WORK_J,x
    jsr VecNextRandom
    and #$07
    sta a:OBJ_WORK_I,x
CircleNearPlayer101E_at0:
    dec a:OBJ_WORK_J,x
    lda a:OBJ_WORK_H,x
    sta z:zTemp00
    lda a:OBJ_WORK_G,x
    sta z:zTemp01
    lda a:OBJ_WORK_F,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_I,x
    asl a
    asl a
    tay
    lda a:OBJ_X_LO
    clc
    adc a:CircleNearPlayer101EPoints,y
    sta z:zTemp08
    lda a:OBJ_X_HI
    adc a:CircleNearPlayer101EPoints+1,y
    sta z:zTemp09
    lda a:OBJ_Y_LO
    clc
    adc a:CircleNearPlayer101EPoints+2,y
    sta z:zTemp0A
    lda a:OBJ_Y_HI
    adc a:CircleNearPlayer101EPoints+3,y
    sta z:zTemp0B
    jsr VecAngleToPoint
    sta z:zTemp02
    lda #$02
    sta z:zTemp00
    lda a:OBJ_WORK_F,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$FE
    sta a:OBJ_WORK_F,x
    sec
    sbc z:zTemp02
    clc
    adc #$04
    cmp #$08
    bcs CircleNearPlayer101E_at1
    lda a:OBJ_WORK_G,x
    cmp #$01
    bcc CircleNearPlayer101E_at2
    lda a:OBJ_WORK_H,x
    cmp #$C0
    bcc CircleNearPlayer101E_at2
    lda #$01
    sta a:OBJ_WORK_G,x
    lda #$C0
    sta a:OBJ_WORK_H,x
    rts
CircleNearPlayer101E_at2:
    lda a:OBJ_WORK_H,x
    clc
    adc #$18
    sta a:OBJ_WORK_H,x
    lda a:OBJ_WORK_G,x
    adc #$00
    sta a:OBJ_WORK_G,x
    rts
CircleNearPlayer101E_at1:
    lda a:OBJ_WORK_G,x
    bne CircleNearPlayer101E_at3
    lda a:OBJ_WORK_H,x
    cmp #$E0
    bcs CircleNearPlayer101E_at3
    lda #$E0
    sta a:OBJ_WORK_H,x
    rts
CircleNearPlayer101E_at3:
    lda a:OBJ_WORK_H,x
    sec
    sbc #$10
    sta a:OBJ_WORK_H,x
    lda a:OBJ_WORK_G,x
    sbc #$00
    sta a:OBJ_WORK_G,x
    rts

; @routine 101E:7D3 FallDroppingKind9D101E
; @run 71:CFD3
; WHAT IT DOES: Falls; clears itself once a screen below (Y high byte 1), else, while OBJ_WORK_E is a multiple of
; 8, starts a kind $9D object at its place in a free slot from $30 (Stage 0A's overlay).
; HOW: ApplyGravity, ApplyVelocityY, FindFreeSlotFrom30, StartObjectAtPlace.
; WAITS: no.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
FallDroppingKind9D101E:
    jsr VecApplyGravity
    jsr VecApplyVelocityY
    lda a:OBJ_Y_HI,x
    cmp #$01
    bne FallDroppingKind9D101E_at0
    jmp VecClearObject
FallDroppingKind9D101E_at0:
    lda a:OBJ_WORK_E,x
    and #$07
    bne FallDroppingKind9D101E_at1
    jsr VecFindFreeSlotFrom30
    bcc FallDroppingKind9D101E_at1
    lda #$9D
    jsr VecStartObjectAtPlace
FallDroppingKind9D101E_at1:
    rts

; @routine 10CA:5A1 StartNextUnlessTaken10CA
; @run 70:ADA1
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken10CAFrames = $ADC5 ; the frame for each OBJ_START_ARG
StartNextUnlessTaken10CA:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken10CA_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken10CAFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken10CA_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken10CA_at0:
    rts

; @routine 117A:720 StartNextUnlessTaken117A
; @run 70:AF20
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken117AFrames = $AF44 ; the frame for each OBJ_START_ARG
StartNextUnlessTaken117A:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken117A_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken117AFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken117A_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken117A_at0:
    rts

; @routine 117F:75F ReturnOnly117F75F
; @run 71:D75F
; WHAT IT DOES: Returns (Stage 0B's overlay).
; HOW: RTS.
; WAITS: no.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
ReturnOnly117F75F:
    rts

; @routine 117F:760 ClearObjectOnly117F760
; @run 71:D760
; WHAT IT DOES: Clears the object (Stage 0B's overlay).
; HOW: JMP ClearObject.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
ClearObjectOnly117F760:
    jmp VecClearObject

; @routine 117F:763 ReturnOnly117F763
; @run 71:D763
; WHAT IT DOES: Returns (Stage 0B's overlay).
; HOW: RTS.
; WAITS: no.
; Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
ReturnOnly117F763:
    rts

; @routine 123B:044 StartNextUnlessTaken123B
; @run 74:B044
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken123BFrames = $B068 ; the frame for each OBJ_START_ARG
StartNextUnlessTaken123B:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken123B_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken123BFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex123B
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken123B_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken123B_at0:
    rts

; @routine 12EA:507 StartNextUnlessTaken12EA
; @run 74:AD07
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken12EAFrames = $AD2B ; the frame for each OBJ_START_ARG
StartNextUnlessTaken12EA:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken12EA_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken12EAFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex12EA
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken12EA_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken12EA_at0:
    rts

; @routine 13FB:155 DrawScript5At13FB155
; @run 70:B155
; WHAT IT DOES: Loads the record and draws tile script 0, item 5: state 0 of JumpByStateTable13FB13D (Secret stage
; 0C's overlay).
; HOW: LoadObjectRecord, DrawTileScript.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
DrawScript5At13FB155:
    jsr VecLoadObjectRecord
    lda #$05
    cly
    jsr VecDrawTileScript
    rts

; @routine 13FB:15F StartWhenThreeThenDraw13FB
; @run 70:B15F
; WHAT IT DOES: State 1 of JumpByStateTable13FB13D. Once the scroll is on screen 3 or later (ScrollXHiScreen), sets
; slot 0's OBJ_WORK_E 3, PlayerStartPose 2 and slot 0's OBJ_WORK_F 0, and tests the player against a box $10 by
; $26; once the state of slot $50 is 3 or more, draws tile script 0, item 6, records the object's event and steps
; the state on (Secret stage 0C's overlay).
; HOW: Compares, ContactWithPlayer at $AA35, DrawTileScript, RecordObjectEvent.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartWhenThreeThenDraw13FB:
    lda a:ScrollXHiScreen
    cmp #$03
    bcc StartWhenThreeThenDraw13FB_at0
    lda #$03
    sta a:OBJ_WORK_E
    lda #$02
    sta a:PlayerStartPose
    stz a:OBJ_WORK_F
    lda #$10
    sta z:zTemp08
    lda #$26
    sta z:zTemp09
    jsr ContactWithPlayer
    lda a:OBJ_STATE+80
    cmp #$03
    bcc StartWhenThreeThenDraw13FB_at0
    lda #$06
    cly
    jsr VecDrawTileScript
    jsr VecRecordObjectEvent
    inc a:OBJ_STATE,x
StartWhenThreeThenDraw13FB_at0:
    rts

; @routine 13FB:192 PushThenFall13FB
; @run 70:B192
; WHAT IT DOES: State 2 of JumpByStateTable13FB13D: tests the player against a box $10 by $26, adds $10/256 to the
; Y speed and moves down by it (Secret stage 0C's overlay).
; HOW: ContactWithPlayer at $AA35, a 16-bit add, ApplyVelocityY.
; WAITS: no.
; Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
; call left them.
PushThenFall13FB:
    lda #$10
    sta z:zTemp08
    lda #$26
    sta z:zTemp09
    jsr ContactWithPlayer
    lda a:OBJ_VY_LO,x
    clc
    adc #$10
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    rts

; @routine 13FB:1B2 ByState13FB1B2
; @run 70:B1B2
; WHAT IT DOES: Runs the routine the table after it gives for the state: StartWithTimerA0_13FB,
; CountThenScript87_13FB, CountThenScript88_13FB, FillSaveBytesThenWait13FB, CountThenScript86_13FB (Secret stage
; 0C's overlay).
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ByState13FB1B2States = $B1C4 ; the routine for each state 0 to 4, a word each
ByState13FB1B2:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:ByState13FB1B2States,y
    sta z:zTemp00
    lda a:ByState13FB1B2States+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 13FB:1CE StartWithTimerA0_13FB
; @run 70:B1CE
; WHAT IT DOES: Loads the record and sets OBJ_WORK_D $A0 (Secret stage 0C's overlay).
; HOW: LoadObjectRecord.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartWithTimerA0_13FB:
    jsr VecLoadObjectRecord
    lda #$A0
    sta a:OBJ_WORK_D,x
    rts

; @routine 13FB:1D7 CountThenScript87_13FB
; @run 70:B1D7
; WHAT IT DOES: Counts OBJ_WORK_D down; at 0 starts script $87 in slot 5, sets OBJ_WORK_D $B4 and steps the state
; on (Secret stage 0C's overlay).
; HOW: DEC, StartScriptSlotKind1 with X kept.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
CountThenScript87_13FB:
    dec a:OBJ_WORK_D,x
    bne CountThenScript87_13FB_at0
    phx
    lda #$87
    ldx #$05
    jsr VecStartScriptSlotKind1
    plx
    lda #$B4
    sta a:OBJ_WORK_D,x
    inc a:OBJ_STATE,x
CountThenScript87_13FB_at0:
    rts

; @routine 13FB:1EE CountThenScript88_13FB
; @run 70:B1EE
; WHAT IT DOES: Counts OBJ_WORK_D down; at 0 starts script $88 in slot 5 and the sole script 0 in slot 3, clears
; slot $10 and starts there the kind a table gives for zField92, and steps the state on (Secret stage 0C's
; overlay).
; HOW: DEC, StartScriptSlotKind1, StartSoleScriptSlot, ClearObjectInY, a table read, StartObjectAtPlace.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
CountThenScript88_13FBKinds = $B215 ; the kind for each zField92
CountThenScript88_13FB:
    dec a:OBJ_WORK_D,x
    bne CountThenScript88_13FB_at0
    phx
    lda #$88
    ldx #$05
    jsr VecStartScriptSlotKind1
    cla
    ldx #$03
    jsr VecStartSoleScriptSlot
    plx
    ldy #$10
    jsr VecClearObjectInY
    phx
    ldx z:zField92
    lda a:CountThenScript88_13FBKinds,x
    plx
    jsr VecStartObjectAtPlace
    inc a:OBJ_STATE,x
CountThenScript88_13FB_at0:
    rts

; @routine 13FB:21B FillSaveBytesThenWait13FB
; @run 70:B21B
; WHAT IT DOES: Writes 1 to SaveBuffer+$2C to +$33 (bytes of the backup file in RAM with no names of their own);
; once slot $10 is empty sets OBJ_WORK_D $50 and steps the state on (Secret stage 0C's overlay).
; HOW: A loop, a test of the kind.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FillSaveBytesThenWait13FB:
    ldy #$2C
    lda #$01
FillSaveBytesThenWait13FB_at0:
    sta a:SaveBuffer,y
    iny
    cpy #$34
    bcc FillSaveBytesThenWait13FB_at0
    lda a:OBJ_KIND+16
    bne FillSaveBytesThenWait13FB_at1
    lda #$50
    sta a:OBJ_WORK_D,x
    inc a:OBJ_STATE,x
FillSaveBytesThenWait13FB_at1:
    rts

; @routine 13FB:235 CountThenScript86_13FB
; @run 70:B235
; WHAT IT DOES: Counts OBJ_WORK_D down; at 0 starts script $86 in slot 5, sets OBJ_WORK_D $60 and state 1 (Secret
; stage 0C's overlay).
; HOW: DEC, StartScriptSlotKind1 with X kept.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
CountThenScript86_13FB:
    dec a:OBJ_WORK_D,x
    bne CountThenScript86_13FB_at0
    phx
    lda #$86
    ldx #$05
    jsr VecStartScriptSlotKind1
    plx
    lda #$60
    sta a:OBJ_WORK_D,x
    lda #$01
    sta a:OBJ_STATE,x
CountThenScript86_13FB_at0:
    rts

; @routine 13FB:24E StartThrownByArg13FB
; @run 70:B24E
; @stop B27A
; WHAT IT DOES: In state 0 loads the record, takes frame $17 and the speeds a table gives for OBJ_WORK_D; later
; runs FallOrClearBelow13FB (Secret stage 0C's overlay).
; HOW: LoadObjectRecord, a four-byte table read, a branch past the table.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartThrownByArg13FBSpeeds = $B27A ; an X speed word and a Y speed word for each OBJ_WORK_D
StartThrownByArg13FB:
    lda a:OBJ_STATE,x
    bne FallOrClearBelow13FB
    jsr VecLoadObjectRecord
    lda #$17
    sta a:OBJ_FRAME,x
    lda a:OBJ_WORK_D,x
    asl a
    asl a
    tay
    lda a:StartThrownByArg13FBSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:StartThrownByArg13FBSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:StartThrownByArg13FBSpeeds+3,y
    sta a:OBJ_VY_HI,x
    lda a:StartThrownByArg13FBSpeeds+2,y
    sta a:OBJ_VY_LO,x
    rts

; @routine 13FB:2BA FallOrClearBelow13FB
; @run 70:B2BA
; WHAT IT DOES: Clears the object once its Y high byte is positive and not 0; otherwise falls without a limit and
; moves (Secret stage 0C's overlay).
; HOW: BEQ and BMI, ApplyGravityUnlimited, ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FallOrClearBelow13FB:
    lda a:OBJ_Y_HI,x
    beq FallOrClearBelow13FB_at0
    bmi FallOrClearBelow13FB_at0
    jmp VecClearObject
FallOrClearBelow13FB_at0:
    jsr VecApplyGravityUnlimited
    jmp VecApplyVelocity

; @routine 13FC:66C ChaseSlot13_13FC
; @run 70:BE6C
; WHAT IT DOES: Animates, moves at angle OBJ_WORK_D with speed OBJ_WORK_E-F, turns toward slot $13 by up to 8 steps
; and speeds up (SpeedUpOnTarget13FC, limit 2, steps 8). Counts OBJ_WORK_I down; when that reaches 0, or when the
; object is within 3 pixels of slot $13 both ways, turns its hit box on at 2, restarts the animation and steps the
; substate on (Secret stage 0C's overlay). It runs in two places.
; HOW: StepObjectFrames with the list at $BAF7, SetVelocityFromAngle, ApplyVelocity, AngleToPoint, TurnAngleToward,
; a call, 16-bit window tests. A phase table names both copies.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
ChaseSlot13_13FC:
    lda #$F7
    sta z:zTemp10
    lda #$BA
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_WORK_F,x
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda #$02
    sta a:WorkByteA
    lda #$08
    sta a:WorkByteB
    lda #$08
    sta a:StreamStepLo
    lda a:OBJ_X_LO+19
    sta z:zTemp08
    lda a:OBJ_X_HI+19
    sta z:zTemp09
    lda a:OBJ_Y_LO+19
    sta z:zTemp0A
    lda a:OBJ_Y_HI+19
    sta z:zTemp0B
    jsr VecAngleToPoint
    sta z:zTemp02
    lda #$08
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$F8
    sta a:OBJ_WORK_D,x
    jsr HomeAroundSlot16_13FC+$51
    dec a:OBJ_WORK_I,x
    beq ChaseSlot13_13FC_at0
    lda a:OBJ_X_LO,x
    sec
    sbc a:OBJ_X_LO+19
    sta z:zTemp00
    lda a:OBJ_X_HI,x
    sbc a:OBJ_X_HI+19
    sta z:zTemp01
    lda z:zTemp00
    clc
    adc #$03
    sta z:zTemp00
    lda z:zTemp01
    adc #$00
    bne ChaseSlot13_13FC_at1
    lda z:zTemp00
    cmp #$07
    bcs ChaseSlot13_13FC_at1
    lda a:OBJ_Y_LO,x
    sec
    sbc a:OBJ_Y_LO+19
    sta z:zTemp00
    lda a:OBJ_Y_HI,x
    sbc a:OBJ_Y_HI+19
    sta z:zTemp01
    lda z:zTemp00
    clc
    adc #$03
    sta z:zTemp00
    lda z:zTemp01
    adc #$00
    bne ChaseSlot13_13FC_at1
    lda z:zTemp00
    cmp #$07
    bcs ChaseSlot13_13FC_at1
ChaseSlot13_13FC_at0:
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
ChaseSlot13_13FC_at1:
    rts

; @routine 13FC:722 OrbitSlot13_13FC
; @run 70:BF22
; WHAT IT DOES: Animates; while slot $13 holds an object, puts itself at that slot's place and moves out from it by
; that slot's speed OBJ_WORK_H-G (X halved) at its OBJ_WORK_F angle turned by a table's offset for OBJ_START_ARG;
; once the slot is empty turns its hit box off, restarts the animation and goes to state 2, substate 0 (Secret
; stage 0C's overlay).
; HOW: StepObjectFrames with the list at $BF70, CopyObjectPlaceBack, SetVelocityFromAngle, ApplyVelocity.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
OrbitSlot13_13FCOffsets = $BF6E ; the angle offset for each OBJ_START_ARG
OrbitSlot13_13FC:
    lda #$70
    sta z:zTemp10
    lda #$BF
    sta z:zTemp11
    jsr VecStepObjectFrames
    ldy #$13
    lda a:OBJ_KIND,y
    beq OrbitSlot13_13FC_at0
    jsr VecCopyObjectPlaceBack
    lda a:OBJ_WORK_H+19
    sta z:zTemp00
    lda a:OBJ_WORK_G+19
    sta z:zTemp01
    lda a:OBJ_WORK_F+19
    ldy a:OBJ_START_ARG,x
    clc
    adc a:OrbitSlot13_13FCOffsets,y
    jsr VecSetVelocityFromAngle
    lda a:OBJ_VX_HI,x
    asl a
    ror a:OBJ_VX_HI,x
    ror a:OBJ_VX_LO,x
    jsr VecApplyVelocity
    rts
OrbitSlot13_13FC_at0:
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$02
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts

; @routine 13FC:7A5 ChaseSlot13Again13FC
; @run 70:BFA5
; WHAT IT DOES: The second copy of ChaseSlot13_13FC, the same bytes; it crosses into sector $13FD (Secret stage
; 0C's overlay).
; HOW: As ChaseSlot13_13FC.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
ChaseSlot13Again13FC:
    lda #$F7
    sta z:zTemp10
    lda #$BA
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_WORK_F,x
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda #$02
    sta a:WorkByteA
    lda #$08
    sta a:WorkByteB
    lda #$08
    sta a:StreamStepLo
    lda a:OBJ_X_LO+19
    sta z:zTemp08
    lda a:OBJ_X_HI+19
    sta z:zTemp09
    lda a:OBJ_Y_LO+19
    sta z:zTemp0A
    lda a:OBJ_Y_HI+19
    sta z:zTemp0B
    jsr VecAngleToPoint
    sta z:zTemp02
    lda #$08
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$F8
    sta a:OBJ_WORK_D,x
    jsr HomeAroundSlot16_13FC+$51
    dec a:OBJ_WORK_I,x
    beq ChaseSlot13Again13FC_at0
    lda a:OBJ_X_LO,x
    sec
    sbc a:OBJ_X_LO+19
    sta z:zTemp00
    lda a:OBJ_X_HI,x
    sbc a:OBJ_X_HI+19
    sta z:zTemp01
    lda z:zTemp00
    clc
    adc #$03
    sta z:zTemp00
    lda z:zTemp01
    adc #$00
    bne ChaseSlot13Again13FC_at1
    lda z:zTemp00
    cmp #$07
    bcs ChaseSlot13Again13FC_at1
    lda a:OBJ_Y_LO,x
    sec
    sbc a:OBJ_Y_LO+19
    sta z:zTemp00
    lda a:OBJ_Y_HI,x
    sbc a:OBJ_Y_HI+19
    sta z:zTemp01
    lda z:zTemp00
    clc
    adc #$03
    sta z:zTemp00
    lda z:zTemp01
    adc #$00
    bne ChaseSlot13Again13FC_at1
    lda z:zTemp00
    cmp #$07
    bcs ChaseSlot13Again13FC_at1
ChaseSlot13Again13FC_at0:
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
ChaseSlot13Again13FC_at1:
    rts

; @routine 13FD:05B OrbitSlot13X13FD
; @run 71:C05B
; WHAT IT DOES: Animates the list OBJ_START_ARG picks; while slot $13 holds an object, puts itself at its place and
; moves out across by that slot's speed at its angle turned by a table's offset; once the slot is empty turns its
; hit box off, sets Y low $BC, restarts the animation, sets bit 4 of the sprite attribute and OBJ_WORK_I $60 and
; steps the substate on (Secret stage 0C's overlay).
; HOW: A word table of lists, StepObjectFrames, CopyObjectPlaceBack, SetVelocityFromAngle, ApplyVelocityX, the
; offset table of OrbitSlot13_13FC.
; WAITS: no.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
OrbitSlot13X13FDOffsets = $BF6E ; the angle offset for each OBJ_START_ARG
OrbitSlot13X13FDLists = $C0B1 ; the frame list for each OBJ_START_ARG, a word each
OrbitSlot13X13FD:
    lda a:OBJ_START_ARG,x
    asl a
    tay
    lda a:OrbitSlot13X13FDLists,y
    sta z:zTemp10
    lda a:OrbitSlot13X13FDLists+1,y
    sta z:zTemp11
    jsr VecStepObjectFrames
    ldy #$13
    lda a:OBJ_KIND,y
    beq OrbitSlot13X13FD_at0
    jsr VecCopyObjectPlaceBack
    lda a:OBJ_WORK_H+19
    sta z:zTemp00
    lda a:OBJ_WORK_G+19
    sta z:zTemp01
    lda a:OBJ_WORK_F+19
    ldy a:OBJ_START_ARG,x
    clc
    adc a:OrbitSlot13X13FDOffsets,y
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocityX
    rts
OrbitSlot13X13FD_at0:
    stz a:OBJ_HITBOX_ON,x
    lda #$BC
    sta a:OBJ_Y_LO,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda a:OBJ_SPRITE_ATTR,x
    ora #$10
    sta a:OBJ_SPRITE_ATTR,x
    lda #$60
    sta a:OBJ_WORK_I,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 13FD:0E9 PuffsThenClear13FD
; @run 71:C0E9
; WHAT IT DOES: Animates, runs MaybeStartKind9C13FD, counts OBJ_WORK_I down and clears the object at 0 (Secret
; stage 0C's overlay).
; HOW: StepObjectFrames with the list at $BAF7, a call, DEC.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
PuffsThenClear13FD:
    lda #$F7
    sta z:zTemp10
    lda #$BA
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr MaybeStartKind9C13FD
    dec a:OBJ_WORK_I,x
    bne PuffsThenClear13FD_at0
    jmp VecClearObject
PuffsThenClear13FD_at0:
    rts

; @routine 13FD:100 MaybeStartKind9C13FD
; @run 71:C100
; WHAT IT DOES: One time in eight, with a free slot from $20, plays sound $13 and starts a kind $9C object there at
; the object's place with Y low $B0 (Secret stage 0C's overlay).
; HOW: NextRandom, FindFreeSlotFrom20, SoundCommand, StartObjectAtPlace.
; WAITS: no.
; Entry: X as the caller set it; Y as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its
; last instruction or call left them.
MaybeStartKind9C13FD:
    jsr VecNextRandom
    and #$07
    bne MaybeStartKind9C13FD_at0
    jsr VecFindFreeSlotFrom20
    bcc MaybeStartKind9C13FD_at0
    lda #$13
    jsr VecSoundCommand
    lda #$9C
    jsr VecStartObjectAtPlace
    lda #$B0
    sta a:OBJ_Y_LO,y
MaybeStartKind9C13FD_at0:
    rts

; @routine 143A:537 StartNextUnlessTaken143A
; @run 74:AD37
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken143AFrames = $AD5B ; the frame for each OBJ_START_ARG
StartNextUnlessTaken143A:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken143A_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken143AFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex143A
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken143A_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken143A_at0:
    rts

; @routine 161A:750 StartNextUnlessTaken161A
; @run 70:AF50
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken161AFrames = $AF74 ; the frame for each OBJ_START_ARG
StartNextUnlessTaken161A:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken161A_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken161AFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken161A_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken161A_at0:
    rts

; @routine 161B:738 CountWorkHThenClear161B
; @run 70:B738
; WHAT IT DOES: Counts OBJ_WORK_H down and clears the object at 0 (Stage 0E's overlay).
; HOW: DEC, a jump.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CountWorkHThenClear161B:
    dec a:OBJ_WORK_H,x
    bne CountWorkHThenClear161B_at0
    jmp VecClearObject
CountWorkHThenClear161B_at0:
    rts

; @routine 16CA:52A StartNextUnlessTaken16CA
; @run 70:AD2A
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken16CAFrames = $AD4E ; the frame for each OBJ_START_ARG
StartNextUnlessTaken16CA:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken16CA_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken16CAFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken16CA_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken16CA_at0:
    rts

; @routine 18DA:532 StartNextUnlessTaken18DA
; @run 70:AD32
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken18DAFrames = $AD56 ; the frame for each OBJ_START_ARG
StartNextUnlessTaken18DA:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken18DA_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken18DAFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken18DA_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken18DA_at0:
    rts

; @routine 1A3B:72C StartNextUnlessTaken1A3B
; @run 74:B72C
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken1A3BFrames = $B750 ; the frame for each OBJ_START_ARG
StartNextUnlessTaken1A3B:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken1A3B_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken1A3BFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex1A3B
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken1A3B_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken1A3B_at0:
    rts

; @routine 1CFA:7FC StartNextUnlessTaken1CFA
; @run 74:AFFC
; WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
; OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
; 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
; HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
; zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
; WAITS: no.
; Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNextUnlessTaken1CFAFrames = $B020 ; the frame for each OBJ_START_ARG
BitMaskFromIndex1CFA = $A959 ; BitMaskFromIndex's bytes in this program
StartNextUnlessTaken1CFA:
    lda a:OBJ_STATE,x
    bne StartNextUnlessTaken1CFA_at0
    jsr VecLoadObjectRecord
    ldy a:OBJ_START_ARG,x
    lda a:StartNextUnlessTaken1CFAFrames,y
    sta a:OBJ_FRAME,x
    jsr BitMaskFromIndex1CFA
    sta z:zTemp00
    and z:zField91
    bne StartNextUnlessTaken1CFA_at0
    txa
    tay
    iny
    jsr VecClearObjectInY
    jsr VecStartObjectAtPlace
StartNextUnlessTaken1CFA_at0:
    rts
