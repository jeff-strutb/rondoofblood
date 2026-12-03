; Tile pieces and the secret stages' and Stages 09 and 10's objects: asm/rondo/object/stage_loose_s_c.s converted for the SA-1.
; Conventions: snes/game/CONVENTIONS.md. Each overlay's tables and frame lists are read from the disc (the @disc lines; a frame list's
; address goes to the callee in zTemp10-11 as this file's own address). The video-chip routines (DrawColumnCell0ECB) are not converted
; (hw/stage_loose_s_c.txt). Word quantities (zTemp pointers and speeds, OBJ_VX, zPushX, the product) are handled as 16-bit; the high or low byte of OBJ_VX/VY/X/Y the original sets alone stays a byte store through the slot doubled once.
.p816
.include "state.inc"
.include "huc.inc"

.export HitTilePiece05CA, BounceThenOpen05CA, HitTilePiece072A, BounceThenOpen072A, HitTilePiece088A, BounceThenOpen088A
.export HitTilePiece09EA, BounceThenOpen09EA, HitTilePiece0B4A, BounceThenOpen0B4A, HitTilePiece0CAA, BounceThenOpen0CAA
.export ShatterStartParts0CAD, ShatterLaterStates0CAD, HitTilePiece0E0A, BounceThenOpen0E0A, HitTilePiece0EBA, BounceThenOpen0EBA
.export RaftFollow0EBC, RollOnBeyond0EBB, ReturnOnly0EBC5A8, LoadFromSide0EBDLater, RunRipple0ECB
.export RunRippleB0ECB, ShowMessage0ECC, HitTilePiece0F6A, BounceThenOpen0F6A, BackAwayFromPlayer0F6C, ReturnOnly0F6C796
.export ReturnOnly0F6D04B, HitTilePiece13FA, BounceThenOpen13FA, HitTilePiece16CA, BounceThenOpen16CA, HitTilePiece18DA
.export BounceThenOpen18DA, FlightBeyond18DC, FlightSecondBeyond18DC, ListBeyond18DC, ListSecondBeyond18DC

; @disc load stage 19
; @disc bytes BounceThenOpen05CACounts 70:AE60 96 at=HitTilePiece05CAItems:3
; @disc load stage 20
; @disc bytes BounceThenOpen072ACounts 70:AE94 96 at=HitTilePiece072AItems:3
; @disc load stage 21
; @disc bytes BounceThenOpen088ACounts 71:C221 96 at=HitTilePiece088AItems:3
; @disc load stage 22
; @disc bytes BounceThenOpen09EACounts 70:BCE1 96 at=HitTilePiece09EAItems:3
; @disc load stage 23
; @disc bytes BounceThenOpen0B4ACounts 70:B36E 96 at=HitTilePiece0B4AItems:3
; @disc load stage 24
; @disc bytes BounceThenOpen0CAACounts 70:AE9C 96 at=HitTilePiece0CAAItems:3
; @disc bytes ShatterLaterStates0CADList 71:C191 5
; @disc load stage 25
; @disc bytes BounceThenOpen0E0ACounts 70:AEF3 96 at=HitTilePiece0E0AItems:3
; @disc load stage 9
; @disc bytes BounceThenOpen0EBACounts 70:AF1C 96 at=HitTilePiece0EBAItems:3
; @disc bytes LoadFromSide0EBDLaterList 71:C417 9
; @disc ptrs ShowMessage0ECCTexts 74:DA19 4
; @disc bytes ShowMessage0ECCStrings 74:DA21 132
; @disc load stage 26
; @disc bytes BounceThenOpen0F6ACounts 70:ADBC 96 at=HitTilePiece0F6AItems:3
; @disc load stage 29
; @disc bytes BounceThenOpen13FACounts 70:AEA6 96 at=HitTilePiece13FAItems:3
; @disc load stage 31
; @disc bytes BounceThenOpen16CACounts 70:AE7C 96 at=HitTilePiece16CAItems:3
; @disc load stage 16
; @disc bytes BounceThenOpen18DACounts 70:AE84 96 at=HitTilePiece18DAItems:3
; @disc bytes FlightBeyond18DCList 70:BC38 21
; @disc bytes FlightBeyond18DCAccels 70:BB6F 4
; @disc bytes FlightSecondBeyond18DCList 70:BC79 13
; @disc bytes FlightSecondBeyond18DCAccels 70:BF3F 4
; @disc bytes ListBeyond18DCList 70:BD98 23
; @disc bytes ListSecondBeyond18DCList 70:BE2C 31
; @disc bytes ListSecondBeyond18DCBoxes 70:BE08 20
; @disc bytes ListSecondBeyond18DCLists 70:BE1C 17

.segment "CODE"
.a8
.i8

; @original HitTilePiece05CA 70:A8A8
; WHAT IT DOES: HitTilePiece101A in secret stage 02's overlay, with its table at $AE63: a hit tile piece's first
; frame; it runs into BounceThenOpen05CA.
; HOW: HitTilePieceBody.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece05CA:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece05CAItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen05CA 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 02's overlay, with its tables at $AE60: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen05CA:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen05CACounts,y
    bcs BounceThenOpen05CA_at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    rep #$20
    .a16
    lda BounceThenOpen05CACounts+6,y                  ; the pair: VX's high byte, VY's high byte
    pha
    sep #$20
    .a8
    txa
    asl a
    tay                         ; Y the slot doubled
    pla
    sta OBJ_VX+1,y
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    rts
BounceThenOpen05CA_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen05CACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay                         ; Y the slot doubled
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    rts

; @original HitTilePiece072A 70:A8A8
; WHAT IT DOES: HitTilePiece101A in secret stage 03's overlay, with its table at $AE97: a hit tile piece's first
; frame; it runs into BounceThenOpen072A.
; HOW: HitTilePieceBody.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece072A:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece072AItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen072A 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 03's overlay, with its tables at $AE94: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen072A:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen072ACounts,y
    bcs BounceThenOpen072A_at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    rep #$20
    .a16
    lda BounceThenOpen072ACounts+6,y                  ; the pair: VX's high byte, VY's high byte
    pha
    sep #$20
    .a8
    txa
    asl a
    tay                         ; Y the slot doubled
    pla
    sta OBJ_VX+1,y
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    rts
BounceThenOpen072A_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen072ACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay                         ; Y the slot doubled
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    rts

; @original HitTilePiece088A 70:A8A8
; WHAT IT DOES: HitTilePiece101A in secret stage 04's overlay, with its table at $C224: a hit tile piece's first
; frame; it runs into BounceThenOpen088A.
; HOW: HitTilePieceBody.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece088A:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece088AItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen088A 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 04's overlay, with its tables at $C221: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen088A:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen088ACounts,y
    bcs BounceThenOpen088A_at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    rep #$20
    .a16
    lda BounceThenOpen088ACounts+6,y                  ; the pair: VX's high byte, VY's high byte
    pha
    sep #$20
    .a8
    txa
    asl a
    tay                         ; Y the slot doubled
    pla
    sta OBJ_VX+1,y
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    rts
BounceThenOpen088A_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen088ACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay                         ; Y the slot doubled
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    rts

; @original HitTilePiece09EA 70:A8A8
; WHAT IT DOES: HitTilePiece101A in secret stage 05's overlay, with its table at $BCE4: a hit tile piece's first
; frame; it runs into BounceThenOpen09EA.
; HOW: HitTilePieceBody.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece09EA:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece09EAItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen09EA 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 05's overlay, with its tables at $BCE1: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen09EA:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen09EACounts,y
    bcs BounceThenOpen09EA_at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    rep #$20
    .a16
    lda BounceThenOpen09EACounts+6,y                  ; the pair: VX's high byte, VY's high byte
    pha
    sep #$20
    .a8
    txa
    asl a
    tay                         ; Y the slot doubled
    pla
    sta OBJ_VX+1,y
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    rts
BounceThenOpen09EA_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen09EACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay                         ; Y the slot doubled
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    rts

; @original HitTilePiece0B4A 70:A8A8
; WHAT IT DOES: HitTilePiece101A in secret stage 06's overlay, with its table at $B371: a hit tile piece's first
; frame; it runs into BounceThenOpen0B4A.
; HOW: HitTilePieceBody.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece0B4A:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece0B4AItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen0B4A 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 06's overlay, with its tables at $B36E: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen0B4A:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen0B4ACounts,y
    bcs BounceThenOpen0B4A_at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    rep #$20
    .a16
    lda BounceThenOpen0B4ACounts+6,y                  ; the pair: VX's high byte, VY's high byte
    pha
    sep #$20
    .a8
    txa
    asl a
    tay                         ; Y the slot doubled
    pla
    sta OBJ_VX+1,y
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    rts
BounceThenOpen0B4A_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen0B4ACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay                         ; Y the slot doubled
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    rts

; @original HitTilePiece0CAA 70:A8A8
; WHAT IT DOES: HitTilePiece101A in secret stage 07's overlay, with its table at $AE9F: a hit tile piece's first
; frame; it runs into BounceThenOpen0CAA.
; HOW: HitTilePieceBody.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece0CAA:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece0CAAItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen0CAA 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 07's overlay, with its tables at $AE9C: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen0CAA:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen0CAACounts,y
    bcs BounceThenOpen0CAA_at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    rep #$20
    .a16
    lda BounceThenOpen0CAACounts+6,y                  ; the pair: VX's high byte, VY's high byte
    pha
    sep #$20
    .a8
    txa
    asl a
    tay                         ; Y the slot doubled
    pla
    sta OBJ_VX+1,y
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    rts
BounceThenOpen0CAA_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen0CAACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay                         ; Y the slot doubled
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    rts

; @original ShatterStartParts0CAD 71:C11F
; WHAT IT DOES: Where ShatterOnHits goes in state 1 once ScrollXLo is $80 or more (secret stage 07's overlay):
; restarts the animation, goes to the next state, steps the part list and goes on a state more when it ends.
; HOW: Two stores, INC, and a branch into ShatterLaterStates0CAD at $C138.
; Entry: X the object. Exit: as the last call, compare or load left them.
ShatterStartParts0CAD:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    bra ShatterLaterStates0CAD_parts

; @original ShatterLaterStates0CAD 71:C135
; WHAT IT DOES: ShatterOnHits in states past 0 when not hit hard (secret stage 07's overlay): in state 2 steps the
; part list and goes on when it ends; in later states steps the list at $C191, moves, and once its X low byte
; equals that of the slot its start argument names, or its X high byte is not 0, records its event and goes.
; HOW: DEC A, StepPartList or StepObjectFrames and ApplyVelocity, then compares; its end is WatchVramForMark's.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object, A its state less 1. Exit: as the last call, compare or load left them.
ShatterLaterStates0CAD:
.a8
.i8
    dec a
    bne ShatterLaterStates0CAD_at0
ShatterLaterStates0CAD_parts:
    CALL StepPartList
    bne ShatterLaterStates0CAD_ret
    inc OBJ_STATE,x
    rts
ShatterLaterStates0CAD_at0:
    rep #$20
    .a16
    lda #.loword(ShatterLaterStates0CADList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    ldy OBJ_START_ARG,x
    tya
    asl a
    tay
    lda OBJ_X,y                 ; the named slot's X low byte (byte data: compared alone)
    pha
    txa
    asl a
    tay                         ; Y this slot doubled
    pla
    cmp OBJ_X,y
    beq ShatterLaterStates0CAD_gone
    lda OBJ_X+1,y               ; its X high byte alone
    bne ShatterLaterStates0CAD_gone
ShatterLaterStates0CAD_ret:                 ; DoNothing, where the original falls
    rts
ShatterLaterStates0CAD_gone:                ; the end of WatchVramForMark, $C18B
    CALL VecRecordObjectEvent
    JUMP VecClearObject

; @original HitTilePiece0E0A 70:A8A8
; WHAT IT DOES: HitTilePiece101A in secret stage 08's overlay, with its table at $AEF6: a hit tile piece's first
; frame; it runs into BounceThenOpen0E0A.
; HOW: HitTilePieceBody.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece0E0A:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece0E0AItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen0E0A 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 08's overlay, with its tables at $AEF3: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen0E0A:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen0E0ACounts,y
    bcs BounceThenOpen0E0A_at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    rep #$20
    .a16
    lda BounceThenOpen0E0ACounts+6,y                  ; the pair: VX's high byte, VY's high byte
    pha
    sep #$20
    .a8
    txa
    asl a
    tay                         ; Y the slot doubled
    pla
    sta OBJ_VX+1,y
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    rts
BounceThenOpen0E0A_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen0E0ACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay                         ; Y the slot doubled
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    rts

; @original HitTilePiece0EBA 70:A8A8
; WHAT IT DOES: HitTilePiece101A in Stage 09's overlay, with its table at $AF1F: a hit tile piece's first frame; it
; runs into BounceThenOpen0EBA.
; HOW: HitTilePieceBody.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece0EBA:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece0EBAItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen0EBA 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in Stage 09's overlay, with its tables at $AF1C: a hit piece bounces a few
; times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen0EBA:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen0EBACounts,y
    bcs BounceThenOpen0EBA_at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    rep #$20
    .a16
    lda BounceThenOpen0EBACounts+6,y                  ; the pair: VX's high byte, VY's high byte
    pha
    sep #$20
    .a8
    txa
    asl a
    tay                         ; Y the slot doubled
    pla
    sta OBJ_VX+1,y
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    rts
BounceThenOpen0EBA_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen0EBACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay                         ; Y the slot doubled
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    rts

; @original RaftFollow0EBC 70:B96F
; WHAT IT DOES: With the player still (X speed 0), sets bit 4 of zPlayerPush, pushes the player by the object's X
; speed and sets bit 0 of its loop flags; otherwise runs RollOnBeyond0EBB (Stage 09's overlay).
; HOW: Loads and stores; runs into LoopFlagBit00EBC_183.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: as the last call, compare or load left them.
RaftFollow0EBC:
.a8
.i8
    rep #$20
    .a16
    lda OBJ_VX
    sep #$20
    .a8
    bne RollOnBeyond0EBB
    SMB_KEEP 4, <zPlayerPush
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    sta <zPushXLo               ; zPushXLo-Hi: one word
    sep #$20
    .a8
    JUMP LoopFlagBit00EBC_183              ; the original runs into it

; @original RollOnBeyond0EBB 70:B995
; WHAT IT DOES: Clears bit 0 of the loop flags and moves along X (Stage 09's overlay).
; HOW: BSR, then a tail JMP to ApplyVelocityX.
; Entry: X the object. Exit: as the last call, compare or load left them.
RollOnBeyond0EBB:
.a8
.i8
    CALL LoopFlagBit00EBC_18C
    JUMP VecApplyVelocityX

; @original ReturnOnly0EBC5A8 70:BDA8
; WHAT IT DOES: Returns (Stage 09's overlay): an RTS the routine beside it branches to.
; HOW: RTS.
; Entry: nothing. Exit: registers and flags kept.
ReturnOnly0EBC5A8:
.a8
.i8
    rts

; @original LoadFromSide0EBDLater 71:C3C9
; WHAT IT DOES: The states of LoadFromSide0EBD after the first (Stage 09's overlay): while OBJ_WORK_H counts down,
; goes when ScrollXHiScreen is the limit or below 2; after that steps the list at $C417, bobs on a cosine of
; OBJ_WORK_D (length $0100), moves, and adds 2 to OBJ_WORK_D.
; HOW: DEC and compares; StepObjectFrames, ScaleByCosine, ApplyVelocity.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: as the last call, compare or load left them.
LoadFromSide0EBDLater:
.a8
.i8
    lda OBJ_WORK_H,x
    beq LoadFromSide0EBDLater_at0
    dec OBJ_WORK_H,x
    lda ScrollXHiScreen
    cmp ScrollXMaxHi
    bne LoadFromSide0EBDLater_at1
    JUMP VecClearObject
LoadFromSide0EBDLater_at1:
    lda ScrollXHiScreen
    cmp #$02
    bcs LoadFromSide0EBDLater_at2
    JUMP VecClearObject
LoadFromSide0EBDLater_at2:
    rts
LoadFromSide0EBDLater_at0:
    rep #$20
    .a16
    lda #.loword(LoadFromSide0EBDLaterList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    rep #$20
    .a16
    lda #$0100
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
    lda <SpriteFlipMask         ; SpriteFlipMask-zPlaneRowsLeft: the product's word, VY's low and high bytes
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocity
    lda OBJ_WORK_D,x
    clc
    adc #$02
    sta OBJ_WORK_D,x
    rts

; @original RunRipple0ECB 74:D409
; WHAT IT DOES: An object of Stage 09's water (the ripples under the player): in state 0 goes to the next state and
; clears the two tables of 24 column bytes at $D90F and $D8F7; after that runs the ripple under the player and the
; column steps with its slot in $D9.
; HOW: A fill loop; two calls with X kept on the stack.
; Entry: X the object. Exit: as the last call, compare or load left them.
RunRipple0ECB:
.a8
.i8
    lda OBJ_STATE,x
    bne RunRipple0ECB_at0
    inc OBJ_STATE,x
    ldy #$17
RunRipple0ECB_at1:
    lda #$00
    sta RunRipple0ECBColumns,y
    sta RunRipple0ECBColumnsB,y
    dey
    bpl RunRipple0ECB_at1
    rts
RunRipple0ECB_at0:
    phx
    stx <zClimbStepBefore
    CALL RippleUnderPlayer0ECB
    CALL StepColumns0ECB
    plx
    rts

; (not converted, hardware) @original DrawColumnCell0ECB 74:D595
; WHAT IT DOES: Writes VRAM words down a column: with the address increment of $10 words set (control high byte
; $10), from the address in zTemp05 and zTemp07, the words at (zTemp00) until a low byte of $FF, then sets the
; increment back (Stage 09's overlay).
; HOW: SelectVdcControl, SelectVramWriteAddress, SelectVramData and a copy loop.
; Entry: zTemp00 the words, zTemp05 and zTemp07 the address. Exit: A 0, Y past the $FF, C set.


; @original RunRippleB0ECB 74:D6BA
; WHAT IT DOES: An object of Stage 09's water (the ripples under the player): in state 0 loads its record and
; clears the two tables of 20 column bytes at $D957 and $D93F; after that runs the ripple under the player and the
; column steps with its slot in $D9.
; HOW: A fill loop; two calls with X kept on the stack.
; Entry: X the object. Exit: as the last call, compare or load left them.
RunRippleB0ECB:
.a8
.i8
    lda OBJ_STATE,x
    bne RunRippleB0ECB_at0
    CALL VecLoadObjectRecord
    ldy #$13
RunRippleB0ECB_at1:
    lda #$00
    sta RunRippleB0ECBColumns,y
    sta RunRippleB0ECBColumnsB,y
    dey
    bpl RunRippleB0ECB_at1
    rts
RunRippleB0ECB_at0:
    phx
    stx <zClimbStepBefore
    CALL RippleUnderPlayerB0ECB
    CALL StepColumnsB0ECB
    plx
    rts

; @original ShowMessage0ECC 74:D987
; WHAT IT DOES: Types a message, a two-byte character every eighth frame (Stage 09's overlay): in state 0 starts
; script $8D, clears the banner area and takes the message the table at $DA19 names by the start argument; in state
; 1 draws the next character, with sound $3B unless it is the full-width space ($81 $40), until a 0 byte; in state
; 2 counts $40 frames and goes.
; HOW: StartScriptSlotKind1, the banner clear, SoundCommand, DrawGlyph0ECC and a 16-bit add.
; Entry: X the object. Exit: as the last call, compare or load left them.
ShowMessage0ECC:
.a8
.i8
    lda OBJ_STATE,x
    bne ShowMessage0ECC_at0
    lda #$05
    sta OBJ_SPRITE_SET,x
    lda #$19
    sta OBJ_FRAME,x
    lda #$03
    sta OBJ_LOOP_FLAGS,x
    lda #$04
    sta OBJ_PACE,x
    inc OBJ_STATE,x
    phx
    lda #$8D
    ldx #$04
    CALL VecStartScriptSlotKind1
    plx
    CALL ClearBannerArea0ECC
    txa
    asl a
    tay
    lda #$D0
    sta OBJ_X,y                 ; the low bytes alone are set: byte data
    lda #$16
    sta OBJ_Y,y
    lda OBJ_START_ARG,x
    asl a
    tay
    lda ShowMessage0ECCTexts,y
    sta OBJ_WORK_E,x
    lda ShowMessage0ECCTexts+1,y
    sta OBJ_WORK_F,x
    rts
ShowMessage0ECC_at0:
    dec a
    bne ShowMessage0ECC_at1
    lda <zWaveCounter
    and #$07
    bne ShowMessage0ECC_at2
    lda OBJ_WORK_E,x
    sta <zTemp00
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda (<zTemp00)
    beq ShowMessage0ECC_at3
    cmp #$81
    bne ShowMessage0ECC_at4
    ldy #$01
    lda (<zTemp00),y
    cmp #$40
    beq ShowMessage0ECC_at5
ShowMessage0ECC_at4:
    lda #$3B
    CALL VecSoundCommand
ShowMessage0ECC_at5:
    CALL DrawGlyph0ECC
    inc OBJ_WORK_D,x
    lda OBJ_WORK_E,x
    clc
    adc #$02
    sta OBJ_WORK_E,x
    bcc ShowMessage0ECC_at6
    inc OBJ_WORK_F,x
ShowMessage0ECC_at6:
    rts
ShowMessage0ECC_at3:
    lda #$40
    sta OBJ_WORK_G,x
    inc OBJ_STATE,x
ShowMessage0ECC_at2:
    rts
ShowMessage0ECC_at1:
    dec OBJ_WORK_G,x
    bne ShowMessage0ECC_at2
    JUMP VecClearObject

; @original HitTilePiece0F6A 70:A8A8
; WHAT IT DOES: HitTilePiece101A in secret stage 09's overlay, with its table at $ADBF: a hit tile piece's first
; frame; it runs into BounceThenOpen0F6A.
; HOW: HitTilePieceBody.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece0F6A:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece0F6AItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen0F6A 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 09's overlay, with its tables at $ADBC: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen0F6A:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen0F6ACounts,y
    bcs BounceThenOpen0F6A_at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    rep #$20
    .a16
    lda BounceThenOpen0F6ACounts+6,y                  ; the pair: VX's high byte, VY's high byte
    pha
    sep #$20
    .a8
    txa
    asl a
    tay                         ; Y the slot doubled
    pla
    sta OBJ_VX+1,y
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    rts
BounceThenOpen0F6A_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen0F6ACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay                         ; Y the slot doubled
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    rts

; @original BackAwayFromPlayer0F6C 70:BCD3
; WHAT IT DOES: Where WalkAndTurnAtEdge goes with the player near: faces by the side of the player, calls $C35F
; with OBJ_WORK_D $0B, takes state 4 and an X speed of -1.25, turned round when facing left (secret stage 09's
; overlay).
; HOW: SideOfPlayer, a call, stores, NegateVelocityX.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: as the last call, compare or load left them.
BackAwayFromPlayer0F6C:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda #$0B
    sta OBJ_WORK_D,x
    CALL ClearAnimationThenStepListC585
    lda #$04
    sta OBJ_STATE,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FEC0
    sta OBJ_VX,y
    sep #$20
    .a8
    lda OBJ_FACING_LEFT,x
    beq BackAwayFromPlayer0F6C_ret
    CALL VecNegateVelocityX
BackAwayFromPlayer0F6C_ret:                 ; the rts WalkAndTurnAtEdge ends at
    rts

; @original ReturnOnly0F6C796 70:BF96
; WHAT IT DOES: Returns (secret stage 09's overlay): an RTS the routine beside it branches to.
; HOW: RTS.
; Entry: nothing. Exit: registers and flags kept.
ReturnOnly0F6C796:
.a8
.i8
    rts

; @original ReturnOnly0F6D04B 70:C04B
; WHAT IT DOES: Returns (secret stage 09's overlay): an RTS the routine beside it branches to.
; HOW: RTS.
; Entry: nothing. Exit: registers and flags kept.
ReturnOnly0F6D04B:
.a8
.i8
    rts

; @original HitTilePiece13FA 70:A8A8
; WHAT IT DOES: HitTilePiece101A in secret stage 0C's overlay, with its table at $AEA9: a hit tile piece's first
; frame; it runs into BounceThenOpen13FA.
; HOW: HitTilePieceBody.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece13FA:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece13FAItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen13FA 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 0C's overlay, with its tables at $AEA6: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen13FA:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen13FACounts,y
    bcs BounceThenOpen13FA_at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    rep #$20
    .a16
    lda BounceThenOpen13FACounts+6,y                  ; the pair: VX's high byte, VY's high byte
    pha
    sep #$20
    .a8
    txa
    asl a
    tay                         ; Y the slot doubled
    pla
    sta OBJ_VX+1,y
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    rts
BounceThenOpen13FA_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen13FACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay                         ; Y the slot doubled
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    rts

; @original HitTilePiece16CA 70:A8A8
; WHAT IT DOES: HitTilePiece101A in secret stage 0E's overlay, with its table at $AE7F: a hit tile piece's first
; frame; it runs into BounceThenOpen16CA.
; HOW: HitTilePieceBody.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece16CA:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece16CAItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen16CA 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 0E's overlay, with its tables at $AE7C: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen16CA:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen16CACounts,y
    bcs BounceThenOpen16CA_at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    rep #$20
    .a16
    lda BounceThenOpen16CACounts+6,y                  ; the pair: VX's high byte, VY's high byte
    pha
    sep #$20
    .a8
    txa
    asl a
    tay                         ; Y the slot doubled
    pla
    sta OBJ_VX+1,y
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    rts
BounceThenOpen16CA_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen16CACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay                         ; Y the slot doubled
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    rts

; @original HitTilePiece18DA 70:A8A8
; WHAT IT DOES: HitTilePiece101A in Stage 10's overlay, with its table at $AE87: a hit tile piece's first frame; it
; runs into BounceThenOpen18DA.
; HOW: HitTilePieceBody.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece18DA:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece18DAItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen18DA 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in Stage 10's overlay, with its tables at $AE84: a hit piece bounces a few
; times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen18DA:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen18DACounts,y
    bcs BounceThenOpen18DA_at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    rep #$20
    .a16
    lda BounceThenOpen18DACounts+6,y                  ; the pair: VX's high byte, VY's high byte
    pha
    sep #$20
    .a8
    txa
    asl a
    tay                         ; Y the slot doubled
    pla
    sta OBJ_VX+1,y
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    rts
BounceThenOpen18DA_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen18DACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay                         ; Y the slot doubled
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    rts

; @original FlightBeyond18DC 70:BC07
; WHAT IT DOES: Stage 10's overlay, the later states of LoadScatterByArg18DC: with a start argument, runs
; FlightSecondBeyond18DC; else steps the list at $BC38 (gone at its end), moves along X and speeds up by the word
; the table at $BB6F gives by facing.
; HOW: StepObjectFrames, ApplyVelocityX and a 16-bit add.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: as the last call, compare or load left them.
FlightBeyond18DC:
.a8
.i8
    lda OBJ_START_ARG,x
    bne FlightSecondBeyond18DC
    rep #$20
    .a16
    lda #.loword(FlightBeyond18DCList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne FlightBeyond18DC_at0
    JUMP VecClearObject
FlightBeyond18DC_at0:
    CALL VecApplyVelocityX
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax                         ; X the slot doubled
    rep #$20
    .a16
    clc
    lda OBJ_VX,x
    adc FlightBeyond18DCAccels,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    rts

; @original FlightSecondBeyond18DC 70:BC4D
; WHAT IT DOES: Stage 10's overlay: steps the list at $BC79 (gone at its end), moves along X and speeds up by the
; word the table at $BF3F gives by facing.
; HOW: StepObjectFrames, ApplyVelocityX and a 16-bit add.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: as the last call, compare or load left them.
FlightSecondBeyond18DC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(FlightSecondBeyond18DCList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne FlightSecondBeyond18DC_at0
    JUMP VecClearObject
FlightSecondBeyond18DC_at0:
    CALL VecApplyVelocityX
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax                         ; X the slot doubled
    rep #$20
    .a16
    clc
    lda OBJ_VX,x
    adc FlightSecondBeyond18DCAccels,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    rts

; @original ListBeyond18DC 70:BD76
; WHAT IT DOES: Where LoadThenList18DC_54D goes with a start argument (Stage 10's overlay): for argument 1 sets the
; sprite attribute $10, steps the list at $BD98 (gone at its end) and starts list $87 on channel 5; for any other
; runs ListSecondBeyond18DC.
; HOW: DEC A, StepObjectFrames, StartListChannelKind2.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object, A its start argument. Exit: as the last call or load left them.
ListBeyond18DC:
.a8
.i8
    dec a
    bne ListSecondBeyond18DC
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    rep #$20
    .a16
    lda #.loword(ListBeyond18DCList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne ListBeyond18DC_at0
    JUMP VecClearObject
ListBeyond18DC_at0:
    phx
    lda #$87
    ldx #$05
    CALL VecStartListChannelKind2
    plx
    rts

; @original ListSecondBeyond18DC 70:BDAF
; WHAT IT DOES: Stage 10's overlay: steps the list at $BE2C (gone at its end), starts on channel 5 the list the
; table at $BE1C gives by the frame less $73, turns the hit box off, and for frames $7F to $83 sets it from the
; four bytes at $BE08 for that frame, with OBJ_WORK_C 2 and OBJ_WORK_B $14.
; HOW: StepObjectFrames, StartListChannelKind2 and table reads.
; 16-BIT: the word quantities of this routine (zTemp pointers and speeds, velocity words) in rep/sep runs; Y (the slot doubled) and A at exit are not the original's, and no caller reads them (the object loop, or a handler that returns at once).
; Entry: X the object. Exit: as the last call, compare or load left them.
ListSecondBeyond18DC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListSecondBeyond18DCList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne ListSecondBeyond18DC_at0
    JUMP VecClearObject
ListSecondBeyond18DC_at0:
    lda OBJ_FRAME,x
    sec
    sbc #$73
    tay
    lda ListSecondBeyond18DCLists,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
    stz OBJ_HITBOX_ON,x
    lda OBJ_FRAME,x
    sec
    sbc #$7F
    cmp #$05
    bcs ListSecondBeyond18DC_at1
    asl a
    asl a
    tay
    lda ListSecondBeyond18DCBoxes,y
    sta OBJ_HITBOX_DX,x
    lda ListSecondBeyond18DCBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda ListSecondBeyond18DCBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda ListSecondBeyond18DCBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda #$02
    sta OBJ_WORK_C,x
    lda #$14
    sta OBJ_WORK_B,x
ListSecondBeyond18DC_at1:
    rts

