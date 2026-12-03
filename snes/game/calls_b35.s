; Object calls, calls_b35: asm/rondo/object/calls_b35.s converted for the SA-1 (9 routines).
.p816
.include "state.inc"
.export BouncingOrb088B, SwingingPlatform0EBC, ThrowBarrels0EBC, PounceChoice101B, LeapingFish101C, ShieldOnSlot10_12DE
.export SwoopingBird161E, StartRingByArg161F, HopThenFall18DB, PounceChoice101B_016, PounceChoice101B_043

.segment "CODE"
.a8
.i8


; @original BouncingOrb088B 70:B2E1
; WHAT IT DOES: Bounces about the screen for OBJ_WORK_G counts, then (sound $54) stops and goes to state 2.
; HOW: The calls in turn. 16-bit: the position-below-$0090 test is one word compare (C identical) and OBJ_VX, OBJ_VY are cleared by word stores (the slot doubled in Y). The low bytes of OBJ_X and OBJ_Y compared with 8-bit limits and stored alone are byte accesses. Flags at exit: dead (the object loop ignores them).
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
BouncingOrb088B:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    bne @at0
    lda #$2B
    CALL VecSoundCommand
    CALL SetWorkDOfSlots18To21_088B
    CALL SpeedFromRandomRow
    CALL VecNextRandom
    and #$7F
    clc
    adc #$40
    sta OBJ_WORK_G,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts
@at0:
    ldy #$06
    CALL StepListByIndex088A
    lda OBJ_WORK_J,x
    and #$01
    bne @at1
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_Y,y
    cmp #$0090                  ; the original: high byte not 0, or low byte $90 or more
    sep #$20
    .a8
    bcs @at1
    lda OBJ_WORK_G,x
    bne @at2
    CALL SetTimersOf12To15
    lda #$54
    CALL VecSoundCommand
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$02
    sta OBJ_STATE,x
    rts
@at2:
    dec OBJ_WORK_G,x
@at1:
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_X,y                 ; the position's low byte alone (byte data)
    cmp #$10
    bcs @at3
    lda #$10
    sta OBJ_X,y
    JUMP VecNegateVelocityX
@at3:
    cmp #$F0
    bcc @at4
    lda #$EF
    sta OBJ_X,y
    JUMP VecNegateVelocityX
@at4:
    lda OBJ_Y,y
    cmp #$10
    bcs @at5
    lda #$10
    sta OBJ_Y,y
    JUMP VecNegateVelocityY
@at5:
    cmp #$C0
    bcc @at6
    lda #$BE
    sta OBJ_Y,y
    JUMP VecNegateVelocityY
@at6:
    rts

; @original SwingingPlatform0EBC 70:BA01
; WHAT IT DOES: Swings at a cosine speed about its anchor (OBJ_WORK_M-N), snapping back to it at each end of the swing.
; HOW: The calls in turn. 16-bit: the amplitude (zTemp00-01) is a word copy from its table, OBJ_VX a word copy of the product (zProduct1-2, the slot doubled in Y, Y pushed and pulled) and, at the swing's turn, a word stored from the negated low result. The carry chain of the position sum stays byte arithmetic: its first carry is dropped by the original's SEC and its high half borrows from OBJ_WORK_M, a separate byte array. The OBJ_WORK pairs are byte arrays. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes SwingingPlatform0EBCAmplitudes 70:BAB6 8
; @disc bytes SwingingPlatform0EBCRates 70:BABA 4
SwingingPlatform0EBC:
    .a8
    .i8
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
    .a16
    lda SwingingPlatform0EBCAmplitudes,y
    sta <zTemp00                ; the amplitude, one word
    sep #$20
    .a8
    lda OBJ_WORK_K,x
    phy
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zProduct1
    sta OBJ_VX,y                ; the product's two bytes, one word
    sep #$20
    .a8
    ply
    lda OBJ_START_ARG,x
    bne @at0
    lda OBJ_WORK_L,x
    clc
    adc SwingingPlatform0EBCRates,y
    sta OBJ_WORK_L,x
    lda OBJ_WORK_K,x
    adc SwingingPlatform0EBCRates+1,y
    sta OBJ_WORK_K,x
    bcc @at1
    stz OBJ_WORK_L,x
    stz OBJ_WORK_K,x
    stz OBJ_X_FRAC,x
    txa
    asl a
    tay
    lda ScrollX+0               ; the original's chain: the first add's carry is dropped (SEC); the high chain uses OBJ_WORK_M,N (separate byte arrays)
    clc
    adc OBJ_X,y
    sec
    sbc OBJ_WORK_N,x
    sta <zTemp00
    lda ScrollXHiScreen
    adc OBJ_X+1,y
    sbc OBJ_WORK_M,x
    sta <zTemp01
    lda <zTemp00
    eor #$FF
    inc a
    rep #$20
    .a16
    and #$00FF
    xba
    sta OBJ_VX,y                ; OBJ_VX: high byte the negated low result, low byte 0
    sep #$20
    .a8
@at1:
    rts
@at0:
    lda OBJ_WORK_K,x
    sta <zTemp00
    lda OBJ_WORK_L,x
    clc
    adc SwingingPlatform0EBCRates,y
    sta OBJ_WORK_L,x
    lda OBJ_WORK_K,x
    adc SwingingPlatform0EBCRates+1,y
    sta OBJ_WORK_K,x
    bpl @at1
    lda <zTemp00
    bmi @at1
    lda #$80
    sta OBJ_WORK_K,x
    stz OBJ_WORK_L,x
    stz OBJ_X_FRAC,x
    txa
    asl a
    tay
    lda ScrollX+0               ; the original's chain: the first add's carry is dropped (SEC); the high chain uses OBJ_WORK_M,N (separate byte arrays)
    clc
    adc OBJ_X,y
    sec
    sbc OBJ_WORK_N,x
    sta <zTemp00
    lda ScrollXHiScreen
    adc OBJ_X+1,y
    sbc OBJ_WORK_M,x
    sta <zTemp01
    lda <zTemp00
    eor #$FF
    inc a
    rep #$20
    .a16
    and #$00FF
    xba
    sta OBJ_VX,y                ; OBJ_VX: high byte the negated low result, low byte 0
    sep #$20
    .a8
    rts

; @original ThrowBarrels0EBC 70:BB0A
; WHAT IT DOES: On screens 1-3 one kind $2F in slot $13; from 5, a kind $AA when slots $13-$1F are empty.
; HOW: The calls in turn. 16-bit: the position test (low byte below $80 and high byte 0) is one word compare against $0080 (C identical). No other word. Flags at exit: dead.
; Entry: X object, Y. Exit: Y the last slot looked at, else kept (it reaches a debris sound).
ThrowBarrels0EBC:
    .a8
    .i8
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    cmp #$0080                  ; the original: low byte negative, or high byte not 0
    sep #$20
    .a8
    bcs @at0
    lda OBJ_WORK_I,x
    cmp #$13
    beq @at0
    cmp #$12
    beq @at0
    lda ScrollXHiScreen
    cmp #$05
    bcc @at1
    lda OBJ_WORK_J,x
    cmp #$02
    bcc @at2
    lda ScrollXHiScreen
    cmp #$0C
    bne @at2
    ldy #$39
    jsr @at3
    lda #$01
    sta OBJ_START_ARG,y
@at2:
    lda OBJ_WORK_I,x
    cmp #$11
    bcs @at0
    ldy #$1F
@at5:
    lda OBJ_KIND,y
    bne @at0
    cpy #$13
    beq @at4
    dey
    bra @at5
@at4:
    lda OBJ_WORK_L,x
    beq @at6
    dec OBJ_WORK_L,x
@at6:
    CALL VecClearObjectInY
    lda #$AA
    CALL VecStartObjectAtPlace
    lda #$80
    sta OBJ_WORK_D,y
@at0:
    rts
@at1:
    lda ScrollXHiScreen
    beq @at0
    cmp #$04
    beq @at0
    ldy #$13
@at3:
    lda OBJ_KIND,y
    bne @at0
    CALL VecClearObjectInY
    lda #$2F
    CALL VecStartObjectAtPlace
    rts

; @original PounceChoice101B 70:B5E7
; WHAT IT DOES: Nearer than $40, or after waiting, jumps (state 6); with slot 3 in use and the player at a pad, a bigger jump (state 7).
; HOW: The calls in turn. No 16-bit quantity: the vertical speed is set by its high byte alone (byte stores, the slot doubled in Y). Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
PounceChoice101B:
    .a8
    .i8
    CALL VecDistanceXToPlayer
    cmp #$40
    bcc PounceChoice101B_at0
    ldy OBJ_KIND+3
    beq PounceChoice101B_at1
    cmp #$58
    bcs PounceChoice101B_at1
    lda BiosPadState
    asl a
    bmi @s1
    JUMP FacePlayerIntoState8_101B
@s1:
PounceChoice101B_016:
    lda #$04
    sta OBJ_WORK_E,x
    CALL SpeedByPlayerSide101B
    lda #$07
    sta OBJ_STATE,x
    txa
    asl a
    tay
    lda #$FC
    sta OBJ_VY+1,y              ; the high byte alone (byte data)
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts
PounceChoice101B_at1:
    lda OBJ_SUBSTATE,x
    bne PounceChoice101B_at2
    CALL PlayerMovesAsFacing101B
    bcc PounceChoice101B_at3
    bne PounceChoice101B_at3
    dec OBJ_WORK_F,x
    bne PounceChoice101B_at4
PounceChoice101B_at0:
PounceChoice101B_043:
    lda #$02
    sta OBJ_WORK_E,x
    CALL SpeedByPlayerSide101B
    lda #$06
    sta OBJ_STATE,x
    txa
    asl a
    tay
    lda #$FA
    sta OBJ_VY+1,y              ; the high byte alone (byte data)
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
PounceChoice101B_at4:
    rts
PounceChoice101B_at3:
    lda #$50
    sta OBJ_WORK_F,x
    inc OBJ_SUBSTATE,x
    rts
PounceChoice101B_at2:
    dec OBJ_WORK_F,x
    bne PounceChoice101B_at4
    JUMP RestartIntoStateTwo101B

; @original LeapingFish101C 70:B97E
; WHAT IT DOES: Leaps (flickering) until it lands, then lies spitting kind $2E every eighth count.
; HOW: The calls in turn. 16-bit: OBJ_VY set to $FF00 and the list pointer loaded by word stores (the slot doubled in Y); the $10 added to the position's low byte alone is a byte access. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 10
; @disc bytes Frames101C_20F 70:BA0F 48
; @disc bytes Frames101C_20C 70:BA0C 4
LeapingFish101C:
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
    dec a
    beq @lb7
    brl @at2
@lb7:
    dec OBJ_WORK_D,x
    bne @at3
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
@at4:
    rts
@at6:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FF00
    sta OBJ_VY,y
    sep #$20
    .a8
    JUMP VecApplyVelocityY
@at3:
    lda OBJ_WORK_D,x
    lsr a
    bcc @at4
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
    .a16
    lda LeapingFish101CLists,y
    sta <zTemp10                ; the list pointer, one word
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at5
    lda OBJ_FRAME,x
    cmp #$5E
    bcs @at6
    CALL VecApplyGravityUnlimited
    lda #$04
    CALL VecStopOnLanding
    bcc @at4
    inc OBJ_STATE,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    pha
    txa
    asl a
    tay
    pla
    clc
    adc OBJ_Y,y                 ; added to the low byte alone, no carry on (byte data)
    sta OBJ_Y,y
    rts
@at5:
    JUMP VecClearObject
@at2:
    dec OBJ_WORK_D,x
    beq @at5
    lda OBJ_WORK_D,x
    and #$07
    beq @lb6
    brl @at4
@lb6:
    CALL VecFindFreeSlotFrom30
    bcs @lb5
    brl @at4
@lb5:
    lda #$2E
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    rts

; @original ShieldOnSlot10_12DE 71:CF83
; WHAT IT DOES: A shield on slot $10: struck lightly it carries the player to its edge and bounces them.
; HOW: The calls in turn. 16-bit: slot 0's OBJ_VY set to $FE00 by one word store. The shield's speeds taken from the hit box offsets are set by their high bytes alone: byte stores (the slot doubled in Y). Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 12
; @disc bytes ShieldOnSlot10_12DEOffsets 71:D010 6
ShieldOnSlot10_12DE:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_HITBOX_ON,x
    ora #$80
    sta OBJ_HITBOX_ON,x
    rts
@at0:
    lda <zGameSubMode
    cmp #$04
    beq @at1
    ldy #$10
    CALL VecCopyObjectPlaceBack
    CALL Slot16FrameIn74To76_12DF
    bcc @at1
    lda OBJ_FACING_LEFT+$10
    sta OBJ_FACING_LEFT,x
    lda #$82
    sta OBJ_HITBOX_ON,x
    lda OBJ_FRAME+$10
    sec
    sbc #$74
    asl a
    tay
    lda ShieldOnSlot10_12DEOffsets,y
    sta OBJ_HITBOX_DX,x
    lda ShieldOnSlot10_12DEOffsets+1,y
    sta OBJ_HITBOX_DY,x
    lda OBJ_WORK_D,x
    bne @at2
    lda OBJ_HIT_TAKEN,x
    beq @at3
    cmp #$05
    bcs @at3
    lda #$01
    sta OBJ_WORK_D,x
@at3:
    rts
@at1:
    stz OBJ_HITBOX_ON,x
    stz OBJ_WORK_D,x
    rts
@at2:
    txa
    asl a
    tay
    lda OBJ_HITBOX_DX,x
    sta OBJ_VX+1,y              ; the high bytes alone (byte data)
    lda OBJ_HITBOX_DY,x
    sta OBJ_VY+1,y
    lda OBJ_FACING_LEFT,x
    beq @at4
    CALL VecNegateVelocityX
@at4:
    CALL VecApplyVelocity
    ldy #$00
    CALL VecCopyObjectPlace
    ldy #$10
    CALL VecCopyObjectPlaceBack
    rep #$20
    .a16
    lda #$FE00
    sta OBJ_VY                  ; slot 0's vertical speed: one word
    sep #$20
    .a8
    lda #$02
    sta OBJ_WORK_E
    stz OBJ_WORK_F
    rts

; @original SwoopingBird161E 71:C9AD
; WHAT IT DOES: Flies in from the side nearer slot 0, bobbing by a cosine, showing the next frame pair while rising.
; HOW: The calls in turn. 16-bit: the new bird's OBJ_Y is slot 0's plus $0C (one word add, unsigned), OBJ_X and OBJ_VX are set by word stores, the vertical speed's sign is tested as a word sign (N identical; Z not read), the sway size (zTemp00-01) is one word store and OBJ_VY a word copy of the product (zProduct1-2), the list pointer one word store (the slot doubled in Y). Slot 0's X low byte sign test and the OBJ_WORK pairs stay byte accesses. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 14
; @disc bytes Frames161E_252 71:CA52 6
SwoopingBird161E:
    .a8
    .i8
    lda OBJ_STATE,x
    beq @lb4
    brl @at0
@lb4:
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_Y
    clc
    adc #$000C
    sta OBJ_Y,y                 ; slot 0's position down $0C, one word add
    sep #$20
    .a8
    lda OBJ_X+0
    bpl @at1
    lda #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
    .a16
    lda #$FFF0
    sta OBJ_X,y
    lda #$0120
    sta OBJ_VX,y
    sep #$20
    .a8
    bra @at2
@at1:
    rep #$20
    .a16
    lda #$0110
    sta OBJ_X,y
    lda #$FEE0
    sta OBJ_VX,y
    sep #$20
    .a8
@at2:
    CALL VecPlayerDistanceSum
    and #$03
    bne @at3
@at3:
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(Frames161E_252)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at4
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y                ; the word's sign (the original tests its high byte)
    sep #$20
    .a8
    bpl @at4
    lda OBJ_FRAME,x
    clc
    adc #$02
    sta OBJ_FRAME,x
@at4:
    CALL VecApplyVelocityX
    rep #$20
    .a16
    lda #$0240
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
    lda OBJ_WORK_F,x
    asl a
    tay
    lda OBJ_WORK_E,x
    clc
    adc #$80
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    adc #$02
    sta OBJ_WORK_D,x
    rts

; @original StartRingByArg161F 71:D409
; WHAT IT DOES: Loads a ring of twelve kind $AA segments (starting its partner on the other side), unless it is one of them.
; HOW: The calls in turn. No 16-bit quantity: the ring's position high byte is moved by one on its own (INC / DEC of the byte, the new slot doubled in X, X pushed and pulled). Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
StartRingByArg161F:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda OBJ_WORK_D,x
    cmp #$02
    bne @s1
    JUMP Frame39_161F
@s1:
    cmp #$03
    bne @lb3
    brl @rts1
@lb3:
    lda #$3A
    sta OBJ_FRAME,x
    lda #$0B
    sta OBJ_WORK_O,x
    lda #$F5
    sta OBJ_WORK_M,x
    lda OBJ_WORK_D,x
    beq @lb2
    brl @at0
@lb2:
    lda #$40
    sta OBJ_WORK_E,x
    ldy OBJ_START_ARG,x
    lda OBJ_KIND,y
    cmp #$AA
    bne @at1
    lda OBJ_WORK_E,y
    eor #$80
    sta OBJ_WORK_E,x
    bra @at2
@at1:
    ldy #$18
    cpx #$18
    bne @at3
    ldy #$24
@at3:
    CALL VecClearObjectInY
    lda #$AA
    CALL VecStartObjectAtPlace
    txa
    sta OBJ_START_ARG,y
    cpx #$18
    bne @at4
    phx
    tya
    asl a
    tax
    inc OBJ_X+1,x               ; the position's high byte alone, up one (byte data)
    plx
    bra @at2
@at4:
    phx
    tya
    asl a
    tax
    dec OBJ_X+1,x
    plx
@at2:
    lda #$0B
    sta <zTemp00
    txa
    tay
    iny
@at5:
    CALL VecClearObjectInY
    lda #$AA
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_D,y
    lda #$5C
    sta OBJ_WORK_I,y
    tya
    dec a
    sta OBJ_WORK_F,y
    iny
    dec <zTemp00
    bne @at5
    lda #$03
    sta OBJ_WORK_D-2,y
    lda #$02
    sta OBJ_WORK_D-1,y
@at0:
    rts
@rts1:
    rts

; @original HopThenFall18DB 70:B735
; WHAT IT DOES: Faces and hops at the end of its list, falling to Y $78; at the next list's end goes back a state.
; HOW: The calls in turn. 16-bit: OBJ_VX from the speed table, OBJ_VY set and cleared by word stores, OBJ_VY plus $1D as one word add, the list pointers as word stores; the "Y in $78-$FF" test (high byte 0, low byte $78 or more) is the word range check (OBJ_Y less $78 against $88, C identical). The landed height's low byte is set alone (byte store). The slot doubled in X or Y. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 16
; @disc bytes HopThenFall18DBSpeeds 70:B6F6 8
; @disc bytes Frames18DB_7CE 70:B7CE 8
; @disc bytes Frames18DB_7D5 70:B7D5 26
HopThenFall18DB:
    .a8
    .i8
    CALL SpawnAtRandom18DB
    CALL HealthByFirstHit18DB
    lda OBJ_SUBSTATE,x
    bne @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
    .a16
    lda #.loword(Frames18DB_7CE)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at1
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda HopThenFall18DBSpeeds,y
    sta OBJ_VX,x
    lda #$FB00
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_SUBSTATE,x
@at1:
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(Frames18DB_7D5)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @lb1
    brl @at2
@lb1:
    CALL SpawnInRow64_18DB
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$001D
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocity
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_Y,y
    sec
    sbc #$0078
    cmp #$0088                  ; the original: high byte 0 and low byte $78 or more
    sep #$20
    .a8
    bcs @at3
    lda #$78
    sta OBJ_Y,y                 ; the low byte alone (byte data)
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sta OBJ_VY,y
    sep #$20
    .a8
    rts
@at2:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
    .a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$18
    sta OBJ_WORK_E,x
    dec OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at3:
    rts

; Tables written from the disc (pointers to routines and lists of this file).
LeapingFish101CLists:                    ; 70:BA08, 2 pointers, written from the disc
    .addr Frames101C_20F
    .addr Frames101C_20C
