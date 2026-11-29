; @routine 05CA:0A8 HitTilePiece05CA
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: HitTilePiece101A in secret stage 02's overlay, with its table at $AE63: a hit tile piece's first
; frame; it runs into BounceThenOpen05CA.
; HOW: HitTilePieceBody.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece05CAItems = $AE63 ; the item of each piece, by OBJ_WORK_E
HitTilePiece05CA:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece05CAItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 05CA:0BC BounceThenOpen05CA
; @run 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 02's overlay, with its tables at $AE60: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; WAITS: no.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen05CACounts = $AE60 ; bounces by piece; 5 on, what it becomes; 6 on, the speeds
BounceThenOpen05CA:
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:BounceThenOpen05CACounts,y
    bcs BounceThenOpen05CA_at0
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:BounceThenOpen05CACounts+6,y
    sta a:OBJ_VX_HI,x
    lda a:BounceThenOpen05CACounts+7,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
BounceThenOpen05CA_at0:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:BounceThenOpen05CACounts+5,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 072A:0A8 HitTilePiece072A
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: HitTilePiece101A in secret stage 03's overlay, with its table at $AE97: a hit tile piece's first
; frame; it runs into BounceThenOpen072A.
; HOW: HitTilePieceBody.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece072AItems = $AE97 ; the item of each piece, by OBJ_WORK_E
HitTilePiece072A:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece072AItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 072A:0BC BounceThenOpen072A
; @run 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 03's overlay, with its tables at $AE94: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; WAITS: no.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen072ACounts = $AE94 ; bounces by piece; 5 on, what it becomes; 6 on, the speeds
BounceThenOpen072A:
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:BounceThenOpen072ACounts,y
    bcs BounceThenOpen072A_at0
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:BounceThenOpen072ACounts+6,y
    sta a:OBJ_VX_HI,x
    lda a:BounceThenOpen072ACounts+7,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
BounceThenOpen072A_at0:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:BounceThenOpen072ACounts+5,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 088A:0A8 HitTilePiece088A
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: HitTilePiece101A in secret stage 04's overlay, with its table at $C224: a hit tile piece's first
; frame; it runs into BounceThenOpen088A.
; HOW: HitTilePieceBody.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece088AItems = $C224 ; the item of each piece, by OBJ_WORK_E
HitTilePiece088A:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece088AItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 088A:0BC BounceThenOpen088A
; @run 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 04's overlay, with its tables at $C221: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; WAITS: no.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen088ACounts = $C221 ; bounces by piece; 5 on, what it becomes; 6 on, the speeds
BounceThenOpen088A:
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:BounceThenOpen088ACounts,y
    bcs BounceThenOpen088A_at0
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:BounceThenOpen088ACounts+6,y
    sta a:OBJ_VX_HI,x
    lda a:BounceThenOpen088ACounts+7,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
BounceThenOpen088A_at0:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:BounceThenOpen088ACounts+5,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 09EA:0A8 HitTilePiece09EA
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: HitTilePiece101A in secret stage 05's overlay, with its table at $BCE4: a hit tile piece's first
; frame; it runs into BounceThenOpen09EA.
; HOW: HitTilePieceBody.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece09EAItems = $BCE4 ; the item of each piece, by OBJ_WORK_E
HitTilePiece09EA:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece09EAItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 09EA:0BC BounceThenOpen09EA
; @run 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 05's overlay, with its tables at $BCE1: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; WAITS: no.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen09EACounts = $BCE1 ; bounces by piece; 5 on, what it becomes; 6 on, the speeds
BounceThenOpen09EA:
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:BounceThenOpen09EACounts,y
    bcs BounceThenOpen09EA_at0
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:BounceThenOpen09EACounts+6,y
    sta a:OBJ_VX_HI,x
    lda a:BounceThenOpen09EACounts+7,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
BounceThenOpen09EA_at0:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:BounceThenOpen09EACounts+5,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 0B4A:0A8 HitTilePiece0B4A
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: HitTilePiece101A in secret stage 06's overlay, with its table at $B371: a hit tile piece's first
; frame; it runs into BounceThenOpen0B4A.
; HOW: HitTilePieceBody.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece0B4AItems = $B371 ; the item of each piece, by OBJ_WORK_E
HitTilePiece0B4A:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece0B4AItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 0B4A:0BC BounceThenOpen0B4A
; @run 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 06's overlay, with its tables at $B36E: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; WAITS: no.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen0B4ACounts = $B36E ; bounces by piece; 5 on, what it becomes; 6 on, the speeds
BounceThenOpen0B4A:
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:BounceThenOpen0B4ACounts,y
    bcs BounceThenOpen0B4A_at0
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:BounceThenOpen0B4ACounts+6,y
    sta a:OBJ_VX_HI,x
    lda a:BounceThenOpen0B4ACounts+7,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
BounceThenOpen0B4A_at0:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:BounceThenOpen0B4ACounts+5,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 0CAA:0A8 HitTilePiece0CAA
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: HitTilePiece101A in secret stage 07's overlay, with its table at $AE9F: a hit tile piece's first
; frame; it runs into BounceThenOpen0CAA.
; HOW: HitTilePieceBody.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece0CAAItems = $AE9F ; the item of each piece, by OBJ_WORK_E
HitTilePiece0CAA:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece0CAAItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 0CAA:0BC BounceThenOpen0CAA
; @run 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 07's overlay, with its tables at $AE9C: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; WAITS: no.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen0CAACounts = $AE9C ; bounces by piece; 5 on, what it becomes; 6 on, the speeds
BounceThenOpen0CAA:
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:BounceThenOpen0CAACounts,y
    bcs BounceThenOpen0CAA_at0
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:BounceThenOpen0CAACounts+6,y
    sta a:OBJ_VX_HI,x
    lda a:BounceThenOpen0CAACounts+7,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
BounceThenOpen0CAA_at0:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:BounceThenOpen0CAACounts+5,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 0CAD:11F ShatterStartParts0CAD
; @run 71:C11F
; WHAT IT DOES: Where ShatterOnHits goes in state 1 once ScrollXLo is $80 or more (secret stage 07's overlay):
; restarts the animation, goes to the next state, steps the part list and goes on a state more when it ends.
; HOW: Two stores, INC, and a branch into ShatterLaterStates0CAD at $C138.
; WAITS: no.
; Entry: X the object. Exit: as the last call, compare or load left them.
ShatterStartParts0CAD:
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_STATE,x
    bra ShatterLaterStates0CAD+3

; @routine 0CAD:135 ShatterLaterStates0CAD
; @run 71:C135
; WHAT IT DOES: ShatterOnHits in states past 0 when not hit hard (secret stage 07's overlay): in state 2 steps the
; part list and goes on when it ends; in later states steps the list at $C191, moves, and once its X low byte
; equals that of the slot its start argument names, or its X high byte is not 0, records its event and goes.
; HOW: DEC A, StepPartList or StepObjectFrames and ApplyVelocity, then compares; its end is WatchVramForMark's.
; WAITS: no.
; Entry: X the object, A its state less 1. Exit: as the last call, compare or load left them.
ShatterLaterStates0CADList = $C191 ; the frame list
ShatterLaterStates0CAD:
    dec a
    bne ShatterLaterStates0CAD_at0
    jsr StepPartList
    bne DoNothing
    inc a:OBJ_STATE,x
    rts
ShatterLaterStates0CAD_at0:
    lda #$91
    sta z:zTemp10
    lda #$C1
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr VecApplyVelocity
    ldy a:OBJ_START_ARG,x
    lda a:OBJ_X_LO,y
    cmp a:OBJ_X_LO,x
    beq WatchVramForMark+38
    lda a:OBJ_X_HI,x
    bne WatchVramForMark+38

; @routine 0E0A:0A8 HitTilePiece0E0A
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: HitTilePiece101A in secret stage 08's overlay, with its table at $AEF6: a hit tile piece's first
; frame; it runs into BounceThenOpen0E0A.
; HOW: HitTilePieceBody.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece0E0AItems = $AEF6 ; the item of each piece, by OBJ_WORK_E
HitTilePiece0E0A:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece0E0AItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 0E0A:0BC BounceThenOpen0E0A
; @run 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 08's overlay, with its tables at $AEF3: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; WAITS: no.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen0E0ACounts = $AEF3 ; bounces by piece; 5 on, what it becomes; 6 on, the speeds
BounceThenOpen0E0A:
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:BounceThenOpen0E0ACounts,y
    bcs BounceThenOpen0E0A_at0
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:BounceThenOpen0E0ACounts+6,y
    sta a:OBJ_VX_HI,x
    lda a:BounceThenOpen0E0ACounts+7,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
BounceThenOpen0E0A_at0:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:BounceThenOpen0E0ACounts+5,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 0EBA:0A8 HitTilePiece0EBA
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: HitTilePiece101A in Stage 09's overlay, with its table at $AF1F: a hit tile piece's first frame; it
; runs into BounceThenOpen0EBA.
; HOW: HitTilePieceBody.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece0EBAItems = $AF1F ; the item of each piece, by OBJ_WORK_E
HitTilePiece0EBA:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece0EBAItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 0EBA:0BC BounceThenOpen0EBA
; @run 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in Stage 09's overlay, with its tables at $AF1C: a hit piece bounces a few
; times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; WAITS: no.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen0EBACounts = $AF1C ; bounces by piece; 5 on, what it becomes; 6 on, the speeds
BounceThenOpen0EBA:
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:BounceThenOpen0EBACounts,y
    bcs BounceThenOpen0EBA_at0
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:BounceThenOpen0EBACounts+6,y
    sta a:OBJ_VX_HI,x
    lda a:BounceThenOpen0EBACounts+7,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
BounceThenOpen0EBA_at0:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:BounceThenOpen0EBACounts+5,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 0EBC:16F RaftFollow0EBC
; @run 70:B96F
; WHAT IT DOES: With the player still (X speed 0), sets bit 4 of zPlayerPush, pushes the player by the object's X
; speed and sets bit 0 of its loop flags; otherwise runs RollOnBeyond0EBB (Stage 09's overlay).
; HOW: Loads and stores; runs into LoopFlagBit00EBC_183.
; WAITS: no.
; Entry: X the object. Exit: as the last call, compare or load left them.
RaftFollow0EBC:
    lda a:OBJ_VX_LO
    ora a:OBJ_VX_HI
    bne RollOnBeyond0EBB
    smb4 z:zPlayerPush
    lda a:OBJ_VX_LO,x
    sta z:zPushXLo
    lda a:OBJ_VX_HI,x
    sta z:zPushXHi

; @routine 0EBC:195 RollOnBeyond0EBB
; @run 70:B995
; WHAT IT DOES: Clears bit 0 of the loop flags and moves along X (Stage 09's overlay).
; HOW: BSR, then a tail JMP to ApplyVelocityX.
; WAITS: no.
; Entry: X the object. Exit: as the last call, compare or load left them.
RollOnBeyond0EBB:
    bsr LoopFlagBit00EBC_18C
    jmp VecApplyVelocityX

; @routine 0EBC:5A8 ReturnOnly0EBC5A8
; @run 70:BDA8
; WHAT IT DOES: Returns (Stage 09's overlay): an RTS the routine beside it branches to.
; HOW: RTS.
; WAITS: no.
; Entry: nothing. Exit: registers and flags kept.
ReturnOnly0EBC5A8:
    rts

; @routine 0EBD:3C9 LoadFromSide0EBDLater
; @run 71:C3C9
; WHAT IT DOES: The states of LoadFromSide0EBD after the first (Stage 09's overlay): while OBJ_WORK_H counts down,
; goes when ScrollXHiScreen is the limit or below 2; after that steps the list at $C417, bobs on a cosine of
; OBJ_WORK_D (length $0100), moves, and adds 2 to OBJ_WORK_D.
; HOW: DEC and compares; StepObjectFrames, ScaleByCosine, ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: as the last call, compare or load left them.
LoadFromSide0EBDLaterList = $C417 ; the frame list
LoadFromSide0EBDLater:
    lda a:OBJ_WORK_H,x
    beq LoadFromSide0EBDLater_at0
    dec a:OBJ_WORK_H,x
    lda a:ScrollXHiScreen
    cmp a:ScrollXMaxHi
    bne LoadFromSide0EBDLater_at1
    jmp VecClearObject
LoadFromSide0EBDLater_at1:
    lda a:ScrollXHiScreen
    cmp #$02
    bcs LoadFromSide0EBDLater_at2
    jmp VecClearObject
LoadFromSide0EBDLater_at2:
    rts
LoadFromSide0EBDLater_at0:
    lda #$17
    sta z:zTemp10
    lda #$C4
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda #$00
    sta z:zTemp00
    lda #$01
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecScaleByCosine
    lda z:zPlaneRowsLeft
    sta a:OBJ_VY_HI,x
    lda z:SpriteFlipMask
    sta a:OBJ_VY_LO,x
    jsr VecApplyVelocity
    lda a:OBJ_WORK_D,x
    clc
    adc #$02
    sta a:OBJ_WORK_D,x
    rts

; @routine 0ECB:409 RunRipple0ECB
; @run 74:D409
; WHAT IT DOES: An object of Stage 09's water (the ripples under the player): in state 0 goes to the next state and
; clears the two tables of 24 column bytes at $D90F and $D8F7; after that runs the ripple under the player and the
; column steps with its slot in $D9.
; HOW: A fill loop; two calls with X kept on the stack.
; WAITS: no.
; Entry: X the object. Exit: as the last call, compare or load left them.
RunRipple0ECBColumnsB = $D8F7 ; a byte a column
RunRipple0ECBColumns = $D90F ; a byte a column
RunRipple0ECB:
    lda a:OBJ_STATE,x
    bne RunRipple0ECB_at0
    inc a:OBJ_STATE,x
    ldy #$17
RunRipple0ECB_at1:
    cla
    sta a:RunRipple0ECBColumns,y
    sta a:RunRipple0ECBColumnsB,y
    dey
    bpl RunRipple0ECB_at1
    rts
RunRipple0ECB_at0:
    phx
    stx z:zClimbStepBefore
    jsr RippleUnderPlayer0ECB
    jsr StepColumns0ECB
    plx
    rts

; @routine 0ECB:595 DrawColumnCell0ECB
; @run 74:D595
; WHAT IT DOES: Writes VRAM words down a column: with the address increment of $10 words set (control high byte
; $10), from the address in zTemp05 and zTemp07, the words at (zTemp00) until a low byte of $FF, then sets the
; increment back (Stage 09's overlay).
; HOW: SelectVdcControl, SelectVramWriteAddress, SelectVramData and a copy loop.
; WAITS: no.
; Entry: zTemp00 the words, zTemp05 and zTemp07 the address. Exit: A 0, Y past the $FF, C set.
DrawColumnCell0ECB:
    jsr VecSelectVdcControl
    lda #$10
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    lda z:zTemp05
    sta a:VDC_DATA_LO
    lda z:zTemp07
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    cly
DrawColumnCell0ECB_at1:
    lda (zTemp00),y
    iny
    cmp #$FF
    beq DrawColumnCell0ECB_at0
    sta a:VDC_DATA_LO
    lda (zTemp00),y
    iny
    sta a:VDC_DATA_HI
    bra DrawColumnCell0ECB_at1
DrawColumnCell0ECB_at0:
    jsr VecSelectVdcControl
    cla
    sta a:VDC_DATA_HI
    rts

; @routine 0ECB:6BA RunRippleB0ECB
; @run 74:D6BA
; WHAT IT DOES: An object of Stage 09's water (the ripples under the player): in state 0 loads its record and
; clears the two tables of 20 column bytes at $D957 and $D93F; after that runs the ripple under the player and the
; column steps with its slot in $D9.
; HOW: A fill loop; two calls with X kept on the stack.
; WAITS: no.
; Entry: X the object. Exit: as the last call, compare or load left them.
RunRippleB0ECBColumnsB = $D93F ; a byte a column
RunRippleB0ECBColumns = $D957 ; a byte a column
RunRippleB0ECB:
    lda a:OBJ_STATE,x
    bne RunRippleB0ECB_at0
    jsr VecLoadObjectRecord
    ldy #$13
RunRippleB0ECB_at1:
    cla
    sta a:RunRippleB0ECBColumns,y
    sta a:RunRippleB0ECBColumnsB,y
    dey
    bpl RunRippleB0ECB_at1
    rts
RunRippleB0ECB_at0:
    phx
    stx z:zClimbStepBefore
    jsr RippleUnderPlayerB0ECB
    jsr StepColumnsB0ECB
    plx
    rts

; @routine 0ECC:187 ShowMessage0ECC
; @run 74:D987
; WHAT IT DOES: Types a message, a two-byte character every eighth frame (Stage 09's overlay): in state 0 starts
; script $8D, clears the banner area and takes the message the table at $DA19 names by the start argument; in state
; 1 draws the next character, with sound $3B unless it is the full-width space ($81 $40), until a 0 byte; in state
; 2 counts $40 frames and goes.
; HOW: StartScriptSlotKind1, the banner clear, SoundCommand, DrawGlyph0ECC and a 16-bit add.
; WAITS: no.
; Entry: X the object. Exit: as the last call, compare or load left them.
ShowMessage0ECCTexts = $DA19 ; the message by start argument, a word each
ShowMessage0ECCClear = $DAA5 ; ClearBannerArea093A's bytes in this program
ShowMessage0ECC:
    lda a:OBJ_STATE,x
    bne ShowMessage0ECC_at0
    lda #$05
    sta a:OBJ_SPRITE_SET,x
    lda #$19
    sta a:OBJ_FRAME,x
    lda #$03
    sta a:OBJ_LOOP_FLAGS,x
    lda #$04
    sta a:OBJ_PACE,x
    inc a:OBJ_STATE,x
    phx
    lda #$8D
    ldx #$04
    jsr VecStartScriptSlotKind1
    plx
    jsr ShowMessage0ECCClear
    lda #$D0
    sta a:OBJ_X_LO,x
    lda #$16
    sta a:OBJ_Y_LO,x
    lda a:OBJ_START_ARG,x
    asl a
    tay
    lda a:ShowMessage0ECCTexts,y
    sta a:OBJ_WORK_E,x
    lda a:ShowMessage0ECCTexts+1,y
    sta a:OBJ_WORK_F,x
    rts
ShowMessage0ECC_at0:
    dec a
    bne ShowMessage0ECC_at1
    lda z:zWaveCounter
    and #$07
    bne ShowMessage0ECC_at2
    lda a:OBJ_WORK_E,x
    sta z:zTemp00
    lda a:OBJ_WORK_F,x
    sta z:zTemp01
    lda (zTemp00)
    beq ShowMessage0ECC_at3
    cmp #$81
    bne ShowMessage0ECC_at4
    ldy #$01
    lda (zTemp00),y
    cmp #$40
    beq ShowMessage0ECC_at5
ShowMessage0ECC_at4:
    lda #$3B
    jsr VecSoundCommand
ShowMessage0ECC_at5:
    jsr DrawGlyph0ECC
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_E,x
    clc
    adc #$02
    sta a:OBJ_WORK_E,x
    bcc ShowMessage0ECC_at6
    inc a:OBJ_WORK_F,x
ShowMessage0ECC_at6:
    rts
ShowMessage0ECC_at3:
    lda #$40
    sta a:OBJ_WORK_G,x
    inc a:OBJ_STATE,x
ShowMessage0ECC_at2:
    rts
ShowMessage0ECC_at1:
    dec a:OBJ_WORK_G,x
    bne ShowMessage0ECC_at2
    jmp VecClearObject

; @routine 0F6A:0A8 HitTilePiece0F6A
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: HitTilePiece101A in secret stage 09's overlay, with its table at $ADBF: a hit tile piece's first
; frame; it runs into BounceThenOpen0F6A.
; HOW: HitTilePieceBody.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece0F6AItems = $ADBF ; the item of each piece, by OBJ_WORK_E
HitTilePiece0F6A:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece0F6AItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 0F6A:0BC BounceThenOpen0F6A
; @run 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 09's overlay, with its tables at $ADBC: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; WAITS: no.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen0F6ACounts = $ADBC ; bounces by piece; 5 on, what it becomes; 6 on, the speeds
BounceThenOpen0F6A:
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:BounceThenOpen0F6ACounts,y
    bcs BounceThenOpen0F6A_at0
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:BounceThenOpen0F6ACounts+6,y
    sta a:OBJ_VX_HI,x
    lda a:BounceThenOpen0F6ACounts+7,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
BounceThenOpen0F6A_at0:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:BounceThenOpen0F6ACounts+5,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 0F6C:4D3 BackAwayFromPlayer0F6C
; @run 70:BCD3
; WHAT IT DOES: Where WalkAndTurnAtEdge goes with the player near: faces by the side of the player, calls $C35F
; with OBJ_WORK_D $0B, takes state 4 and an X speed of -1.25, turned round when facing left (secret stage 09's
; overlay).
; HOW: SideOfPlayer, a call, stores, NegateVelocityX.
; WAITS: no.
; Entry: X the object. Exit: as the last call, compare or load left them.
BackAwayFromPlayer0F6C:
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    lda #$0B
    sta a:OBJ_WORK_D,x
    jsr ClearAnimationThenStepListC585
    lda #$04
    sta a:OBJ_STATE,x
    lda #$C0
    sta a:OBJ_VX_LO,x
    lda #$FE
    sta a:OBJ_VX_HI,x
    lda a:OBJ_FACING_LEFT,x
    beq WalkAndTurnAtEdge+46
    jmp VecNegateVelocityX

; @routine 0F6C:796 ReturnOnly0F6C796
; @run 70:BF96
; WHAT IT DOES: Returns (secret stage 09's overlay): an RTS the routine beside it branches to.
; HOW: RTS.
; WAITS: no.
; Entry: nothing. Exit: registers and flags kept.
ReturnOnly0F6C796:
    rts

; @routine 0F6D:04B ReturnOnly0F6D04B
; @run 70:C04B
; WHAT IT DOES: Returns (secret stage 09's overlay): an RTS the routine beside it branches to.
; HOW: RTS.
; WAITS: no.
; Entry: nothing. Exit: registers and flags kept.
ReturnOnly0F6D04B:
    rts

; @routine 13FA:0A8 HitTilePiece13FA
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: HitTilePiece101A in secret stage 0C's overlay, with its table at $AEA9: a hit tile piece's first
; frame; it runs into BounceThenOpen13FA.
; HOW: HitTilePieceBody.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece13FAItems = $AEA9 ; the item of each piece, by OBJ_WORK_E
HitTilePiece13FA:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece13FAItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 13FA:0BC BounceThenOpen13FA
; @run 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 0C's overlay, with its tables at $AEA6: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; WAITS: no.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen13FACounts = $AEA6 ; bounces by piece; 5 on, what it becomes; 6 on, the speeds
BounceThenOpen13FA:
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:BounceThenOpen13FACounts,y
    bcs BounceThenOpen13FA_at0
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:BounceThenOpen13FACounts+6,y
    sta a:OBJ_VX_HI,x
    lda a:BounceThenOpen13FACounts+7,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
BounceThenOpen13FA_at0:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:BounceThenOpen13FACounts+5,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 16CA:0A8 HitTilePiece16CA
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: HitTilePiece101A in secret stage 0E's overlay, with its table at $AE7F: a hit tile piece's first
; frame; it runs into BounceThenOpen16CA.
; HOW: HitTilePieceBody.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece16CAItems = $AE7F ; the item of each piece, by OBJ_WORK_E
HitTilePiece16CA:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece16CAItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 16CA:0BC BounceThenOpen16CA
; @run 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in secret stage 0E's overlay, with its tables at $AE7C: a hit piece bounces a
; few times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; WAITS: no.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen16CACounts = $AE7C ; bounces by piece; 5 on, what it becomes; 6 on, the speeds
BounceThenOpen16CA:
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:BounceThenOpen16CACounts,y
    bcs BounceThenOpen16CA_at0
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:BounceThenOpen16CACounts+6,y
    sta a:OBJ_VX_HI,x
    lda a:BounceThenOpen16CACounts+7,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
BounceThenOpen16CA_at0:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:BounceThenOpen16CACounts+5,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 18DA:0A8 HitTilePiece18DA
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: HitTilePiece101A in Stage 10's overlay, with its table at $AE87: a hit tile piece's first frame; it
; runs into BounceThenOpen18DA.
; HOW: HitTilePieceBody.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece18DAItems = $AE87 ; the item of each piece, by OBJ_WORK_E
HitTilePiece18DA:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece18DAItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 18DA:0BC BounceThenOpen18DA
; @run 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in Stage 10's overlay, with its tables at $AE84: a hit piece bounces a few
; times, then notes itself broken in zField8F and becomes what it holds.
; HOW: BounceThenOpenBody.
; WAITS: no.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen18DACounts = $AE84 ; bounces by piece; 5 on, what it becomes; 6 on, the speeds
BounceThenOpen18DA:
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:BounceThenOpen18DACounts,y
    bcs BounceThenOpen18DA_at0
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:BounceThenOpen18DACounts+6,y
    sta a:OBJ_VX_HI,x
    lda a:BounceThenOpen18DACounts+7,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
BounceThenOpen18DA_at0:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:BounceThenOpen18DACounts+5,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 18DC:407 FlightBeyond18DC
; @run 70:BC07
; @stop BC38
; WHAT IT DOES: Stage 10's overlay, the later states of LoadScatterByArg18DC: with a start argument, runs
; FlightSecondBeyond18DC; else steps the list at $BC38 (gone at its end), moves along X and speeds up by the word
; the table at $BB6F gives by facing.
; HOW: StepObjectFrames, ApplyVelocityX and a 16-bit add.
; WAITS: no.
; Entry: X the object. Exit: as the last call, compare or load left them.
FlightBeyond18DCAccels = $BB6F ; X speed gain by facing, a word each
FlightBeyond18DC:
    lda a:OBJ_START_ARG,x
    bne FlightSecondBeyond18DC
    lda #$38
    sta z:zTemp10
    lda #$BC
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne FlightBeyond18DC_at0
    jmp VecClearObject
FlightBeyond18DC_at0:
    jsr VecApplyVelocityX
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:OBJ_VX_LO,x
    clc
    adc a:FlightBeyond18DCAccels,y
    sta a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,x
    adc a:FlightBeyond18DCAccels+1,y
    sta a:OBJ_VX_HI,x
    rts

; @routine 18DC:44D FlightSecondBeyond18DC
; @run 70:BC4D
; @stop BC79
; WHAT IT DOES: Stage 10's overlay: steps the list at $BC79 (gone at its end), moves along X and speeds up by the
; word the table at $BF3F gives by facing.
; HOW: StepObjectFrames, ApplyVelocityX and a 16-bit add.
; WAITS: no.
; Entry: X the object. Exit: as the last call, compare or load left them.
FlightSecondBeyond18DCAccels = $BF3F ; X speed gain by facing, a word each
FlightSecondBeyond18DC:
    lda #$79
    sta z:zTemp10
    lda #$BC
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne FlightSecondBeyond18DC_at0
    jmp VecClearObject
FlightSecondBeyond18DC_at0:
    jsr VecApplyVelocityX
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:OBJ_VX_LO,x
    clc
    adc a:FlightSecondBeyond18DCAccels,y
    sta a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,x
    adc a:FlightSecondBeyond18DCAccels+1,y
    sta a:OBJ_VX_HI,x
    rts

; @routine 18DC:576 ListBeyond18DC
; @run 70:BD76
; @stop BD98
; WHAT IT DOES: Where LoadThenList18DC_54D goes with a start argument (Stage 10's overlay): for argument 1 sets the
; sprite attribute $10, steps the list at $BD98 (gone at its end) and starts list $87 on channel 5; for any other
; runs ListSecondBeyond18DC.
; HOW: DEC A, StepObjectFrames, StartListChannelKind2.
; WAITS: no.
; Entry: X the object, A its start argument. Exit: as the last call or load left them.
ListBeyond18DC:
    dec a
    bne ListSecondBeyond18DC
    lda #$10
    sta a:OBJ_SPRITE_ATTR,x
    lda #$98
    sta z:zTemp10
    lda #$BD
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne ListBeyond18DC_at0
    jmp VecClearObject
ListBeyond18DC_at0:
    phx
    lda #$87
    ldx #$05
    jsr VecStartListChannelKind2
    plx
    rts

; @routine 18DC:5AF ListSecondBeyond18DC
; @run 70:BDAF
; WHAT IT DOES: Stage 10's overlay: steps the list at $BE2C (gone at its end), starts on channel 5 the list the
; table at $BE1C gives by the frame less $73, turns the hit box off, and for frames $7F to $83 sets it from the
; four bytes at $BE08 for that frame, with OBJ_WORK_C 2 and OBJ_WORK_B $14.
; HOW: StepObjectFrames, StartListChannelKind2 and table reads.
; WAITS: no.
; Entry: X the object. Exit: as the last call, compare or load left them.
ListSecondBeyond18DCBoxes = $BE08 ; four bytes for each frame from $7F
ListSecondBeyond18DCLists = $BE1C ; the channel list by frame less $73
ListSecondBeyond18DC:
    lda #$2C
    sta z:zTemp10
    lda #$BE
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne ListSecondBeyond18DC_at0
    jmp VecClearObject
ListSecondBeyond18DC_at0:
    lda a:OBJ_FRAME,x
    sec
    sbc #$73
    tay
    lda a:ListSecondBeyond18DCLists,y
    phx
    ldx #$05
    jsr VecStartListChannelKind2
    plx
    stz a:OBJ_HITBOX_ON,x
    lda a:OBJ_FRAME,x
    sec
    sbc #$7F
    cmp #$05
    bcs ListSecondBeyond18DC_at1
    asl a
    asl a
    tay
    lda a:ListSecondBeyond18DCBoxes,y
    sta a:OBJ_HITBOX_DX,x
    lda a:ListSecondBeyond18DCBoxes+1,y
    sta a:OBJ_HITBOX_DY,x
    lda a:ListSecondBeyond18DCBoxes+2,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:ListSecondBeyond18DCBoxes+3,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    lda #$02
    sta a:OBJ_WORK_C,x
    lda #$14
    sta a:OBJ_WORK_B,x
ListSecondBeyond18DC_at1:
    rts
