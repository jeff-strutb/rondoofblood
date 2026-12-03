; Maria's item 4: asm/rondo/object/maria_item4.s converted for the SA-1 (13 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export MariaStateItem4, MariaItem4Start, MariaItem4Landed, MariaItem4CopyTiles
.export MariaItem4Jump, MariaItem4ToAir, MariaItem4Walk, MariaItem4Still
.export MariaItem4Blocked, MariaItem4Air, MariaItem4End, MariaItem4Cancel
.export MariaStateSequence

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc code MariaItem4Steps 6D:B6B7 3
; @disc bytes MariaItem4WalkSpeeds 6D:B809 4


; @original MariaStateItem4 6D:B6AE
; WHAT IT DOES: State $10, item 4: slot 5's hitbox off, then the step's handler from MariaItem4Steps (start, walk,
; air).
; HOW: STZ, MariaStepIndex, the JMP (table,X).
; Entry: nothing. Exit: nothing its caller reads.
MariaStateItem4:
.a8
.i8
    stz OBJ_HITBOX_ON+5
    CALL MariaStepIndex
    jmp (MariaItem4Steps,x)

; @original MariaItem4Start 6D:B6BD
; WHAT IT DOES: Item 4's step 0: the columns, a landing; while her animation runs, nothing more; then its tiles copied,
; four words a frame; when they are done, on a floor her column stands on or with a mark under her, she lands
; (MariaItem4Landed); else standing still, in the air.
; HOW: MariaReadColumns, MariaLandOnFloor, MariaAnimationWait (which ends the step while it runs); MariaItem4CopyTiles's
; Z; MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn, the columns' bits 2 and 5; MariaItem4Still and the JMP to
; MariaItem4ToAir.
; Entry: nothing. Exit: nothing its caller reads.
MariaItem4Start:
.a8
.i8
    CALL MariaReadColumns
    CALL MariaLandOnFloor
    CALL MariaAnimationRunning
    beq @aw25
    rts
@aw25:  ; the original drops its return address and ends the caller
    jsr MariaItem4CopyTiles
    beq MariaItem4Start_at0
    rts
MariaItem4Start_at0:
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcc MariaItem4Start_at1
    CALL MariaSolidUnderColumn
    beq MariaItem4Landed
MariaItem4Start_at1:
    lda RichterColumnHit
    ora RichterColumnHit+1
    ora RichterColumnHit+2
    and #$24
    bne MariaItem4Landed
    jsr MariaItem4Still
    jmp MariaItem4ToAir

; @original MariaItem4Landed 6D:B6EC
; WHAT IT DOES: Item 4 on the ground: animation $28, standing still, step 1.
; HOW: MariaSetAnimation, MariaItem4Still, the store.
; Entry: nothing. Exit: nothing its callers read.
MariaItem4Landed:
.a8
.i8
    lda #$28
    CALL MariaSetAnimation
    jsr MariaItem4Still
    lda #$01
    sta OBJ_SUBSTATE
    rts

; @original MariaItem4CopyTiles 6D:B6FA
; WHAT IT DOES: Copies one pixel row (the four planes: the original's four VRAM words $10 apart) of item 4's tiles from the
; cell $6Fxx to the cell $6Cxx at the row OBJ_FLASH_FRAMES gives (from $10 on, the second cell, row less $10), and counts
; OBJ_FLASH_FRAMES on; Z set once it reaches $20.
; HOW: The original's four MariaCopyVramWord calls are one SprCopyRowSlot (snes/native/sprites.s): h = frame >> 4 names the source
; slot (SprMariaSrc) and the destination slot (SprMariaDst), the row is frame & 15; INC of OBJ_FLASH_FRAMES, CMP #$20.
; Entry: nothing. Exit: Z (true) when OBJ_FLASH_FRAMES has counted to $20; its one caller branches on it. X kept.
MariaItem4CopyTiles:
.a8
.i8
    phx
    lda OBJ_FLASH_FRAMES
    lsr a
    lsr a
    lsr a
    lsr a
    tax                             ; h, the cell's half
    lda f:SprMariaSrc,x
    tay                             ; the source slot
    lda f:SprMariaDst,x
    pha                             ; the destination slot
    lda OBJ_FLASH_FRAMES
    and #$0F
    tax                             ; the pixel row
    pla
    CALL SprCopyRowSlot
    plx
    inc OBJ_FLASH_FRAMES
    lda OBJ_FLASH_FRAMES
    cmp #$20
    rts

; @original MariaItem4Jump 6D:B752
; WHAT IT DOES: Item 4's jump: lifted three rows, Y speed $FE80, then in the air.
; HOW: MariaLiftThree, one 16-bit store of $FE80 to the word OBJ_VY (A, N, Z differ from the original's high byte; MariaItem4ToAir loads A at once), on into MariaItem4ToAir. Also 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: nothing its caller reads.
MariaItem4Jump:
.a8
.i8
    CALL MariaLiftThree
    rep #$20
.a16
    lda #$FE80
    sta OBJ_VY
    sep #$20
.a8

; @original MariaItem4ToAir 6D:B75F
; WHAT IT DOES: Item 4 in the air: the pad's third and fourth overrides cleared, step 2.
; HOW: The stores.
; Entry: nothing. Exit: nothing its callers read.
MariaItem4ToAir:
.a8
.i8
    stz PadOverrides+2
    stz PadOverrides+3
    lda #$02
    sta OBJ_SUBSTATE
    rts

; @original MariaItem4Walk 6D:B76B
; WHAT IT DOES: Item 4's walk (step 1): no X speed; called off, it ends; the columns and her footing (a row lower too,
; else in the air); on a mark the pad's third and fourth overrides follow whether she is low on the screen ($B0); the
; jump; a landing; then right or left held and not blocked a pixel that way, she walks ($0050 or $FFB0) with her
; animation; else she stands still.
; HOW: MariaStopX, MariaItem4Cancel and the JMP to MariaItem4End; MariaReadColumns, MariaHasNoFooting, the columns' bits;.
; MariaJumpPressed and the JMP to MariaItem4Jump; MariaLandOnFloor; BBR5 and BBR7 of zPadHeld; MariaItem4Blocked under
; PHP and PLP; MariaAnimationTick, MariaItem4WalkSpeeds. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: none reproduced (the routine's exit is read by nothing). Also 16-bit: MariaItem4WalkSpeeds, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: nothing its caller reads.
MariaItem4Walk:
.a8
.i8
    CALL MariaStopX
    jsr MariaItem4Cancel
    bcc MariaItem4Walk_to1
    jmp MariaItem4End
MariaItem4Walk_to1:
    CALL MariaReadColumns
    CALL MariaHasNoFooting
    bcc MariaItem4Walk_at0
    lda RichterColumnHit
    ora RichterColumnHit+1
    ora RichterColumnHit+2
    and #$24
    bne MariaItem4Walk_at1
    inc OBJ_Y
    CALL MariaReadColumns
    CALL MariaHasNoFooting
    bcc MariaItem4Walk_at0
    jmp MariaItem4ToAir
MariaItem4Walk_at1:
    stz PadOverrides+2
    stz PadOverrides+3
    lda OBJ_Y
    cmp #$B0
    bcc MariaItem4Walk_at0
    lda #$01
    sta PadOverrides+2
    sta PadOverrides+3
MariaItem4Walk_at0:
    CALL MariaJumpPressed
    bcc MariaItem4Walk_to2
    jmp MariaItem4Jump
MariaItem4Walk_to2:
    CALL MariaLandOnFloor
    BBR_KEEP 5, <zPadHeld, MariaItem4Walk_to3
    stz OBJ_FACING_LEFT
    inc OBJ_X
    jsr MariaItem4Blocked
    php
    dec OBJ_X
    plp
    bne MariaItem4Walk_at2
    bra MariaItem4Walk_at3
MariaItem4Walk_to3:
    BBR_KEEP 7, <zPadHeld, MariaItem4Still
    lda #$01
    sta OBJ_FACING_LEFT
    dec OBJ_X
    jsr MariaItem4Blocked
    php
    inc OBJ_X
    plp
    bne MariaItem4Walk_at2
MariaItem4Walk_at3:
    CALL MariaAnimationTick
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
.a16
    lda MariaItem4WalkSpeeds,y
    sta OBJ_VX
    sep #$20
.a8
    bra MariaItem4Still_to1
MariaItem4Walk_at2:
    CALL MariaStopX

; @original MariaItem4Still 6D:B7FA
; WHAT IT DOES: Item 4 standing still: frame $42; then the pad override of the side she faces away from cleared.
; HOW: The store; OBJ_FACING_LEFT XOR 1 indexes PadOverrides' third byte on.
; Entry: nothing. Exit: nothing its callers read.
MariaItem4Still:
.a8
.i8
    lda #$42
    sta OBJ_FRAME
MariaItem4Still_to1:
    lda OBJ_FACING_LEFT
    eor #$01
    tax
    stz PadOverrides+2,x
    rts

; @original MariaItem4Blocked 6D:B80D
; WHAT IT DOES: Whether item 4's walk is blocked at the low columns: with a mark under her (bits 2 or 5 of the three
; columns), any of bits 2 and 5 of MariaLowColumnsBlocked's answer, else its bit 5.
; HOW: MariaLowColumnsBlocked, the AND; then CPX #2 and CPX #0, whose branches both go to the RTS.
; Entry: nothing. Exit: Z (the result): set when the way ahead is open (no blocking bits, or X 2 or 0 from the
; column check); its callers branch on it after the nudge back (PHP, PLP).
MariaItem4Blocked:
.a8
.i8
    lda RichterColumnHit
    ora RichterColumnHit+1
    ora RichterColumnHit+2
    and #$24
    beq MariaItem4Blocked_at0
    CALL MariaLowColumnsBlocked
    and #$24
    bra MariaItem4Blocked_at1
MariaItem4Blocked_at0:
    CALL MariaLowColumnsBlocked
    and #$20
MariaItem4Blocked_at1:
    beq MariaItem4Blocked_at2
    cpx #$02
    beq MariaItem4Blocked_at2
    cpx #$00
    beq MariaItem4Blocked_at2
MariaItem4Blocked_at2:
    rts

; @original MariaItem4Air 6D:B831
; WHAT IT DOES: Item 4 in the air (step 2): called off, it ends; falling, on a floor her column stands on or a column
; with bit 2 or 5 she lands: her Y up by the column's row, slots 1 and 2 as kind 5, sound $30 hard (Y speed $06xx or
; more) or $4A, no speed, and on the ground; else the bit-3 burst; gravity $0048 held at $07xx; at $06xx or more down,
; slot 5's hitbox is live.
; HOW: MariaItem4Cancel and the JMP to MariaItem4End; MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn, TST of
; RichterColumnHit by X; MariaReplaceSlotsOneTwoKind5, SoundCommand, MariaStopMoving and the JMP to MariaItem4Landed;
; MariaCheckBit3Under; the 16-bit add of $0048 to the word OBJ_VY (A, N, Z reproduced from the high byte by xba: the branch reads N, the compare with 7 reads A). Also 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: nothing its caller reads.
MariaItem4Air:
.a8
.i8
    jsr MariaItem4Cancel
    bcc MariaItem4Air_at0
    jmp MariaItem4End
MariaItem4Air_at0:
    lda OBJ_VY+1
    bmi MariaItem4Air_at1
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcc MariaItem4Air_at2
    CALL MariaSolidUnderColumn
    beq MariaItem4Air_at3
MariaItem4Air_at2:
    ldx #$00
    TST_KEEP $24, {RichterColumnHit,x}
    bne MariaItem4Air_at3
    inx
    TST_KEEP $24, {RichterColumnHit,x}
    bne MariaItem4Air_at3
    inx
    TST_KEEP $24, {RichterColumnHit,x}
    bne MariaItem4Air_at3
    CALL MariaCheckBit3Under
MariaItem4Air_at1:
    rep #$20
.a16
    lda OBJ_VY
    clc
    adc #$0048
    sta OBJ_VY
    sep #$20
.a8
    xba
    bmi MariaItem4Air_at4
    cmp #$07
    bcc MariaItem4Air_at4
    stz OBJ_VY
MariaItem4Air_at4:
    lda OBJ_VY+1
    bmi MariaItem4Air_at5
    cmp #$06
    bcc MariaItem4Air_at5
    lda #$01
    sta OBJ_HITBOX_ON+5
MariaItem4Air_at5:
    rts
MariaItem4Air_at3:
    lda OBJ_Y
    sec
    sbc RichterColumnRow,x
    sta OBJ_Y
    CALL MariaReplaceSlotsOneTwoKind5
    lda OBJ_VY+1
    cmp #$06
    bcc MariaItem4Air_at6
    lda #$30
    CALL VecSoundCommand
    bra MariaItem4Air_at7
MariaItem4Air_at6:
    lda #$4A
    CALL VecSoundCommand
MariaItem4Air_at7:
    CALL MariaStopMoving
    jmp MariaItem4Landed

; @original MariaItem4End 6D:B8C6
; WHAT IT DOES: Ends item 4: slot 5 as kind 9 (MariaClearSlot5AsKind9), the hit timer $30; in the air (step 2) she
; falls, else she jumps.
; HOW: A BSR to MariaClearSlot5AsKind9; the JMPs to MariaToFall and MariaJump.
; Entry: nothing. Exit: nothing its callers read.
MariaItem4End:
.a8
.i8
    CALL MariaClearSlot5AsKind9
    lda #$30
    sta OBJ_ANIM_TIMER
    lda OBJ_SUBSTATE
    cmp #$02
    bne MariaItem4End_to1
    JUMP MariaToFall
MariaItem4End_to1:
    JUMP MariaJump

; @original MariaItem4Cancel 6D:B8DA
; WHAT IT DOES: Whether item 4 is called off: button II pressed with up held.
; HOW: Bit 1 of zPadPressed, bit 4 of zPadHeld.
; Entry: nothing. Exit: C (the result) set when II is pressed with up held; its callers branch on C.
MariaItem4Cancel:
.a8
.i8
    lda <zPadPressed
    and #$02
    beq MariaItem4Cancel_at0
    lda <zPadHeld
    and #$10
    beq MariaItem4Cancel_at0
    sec
    rts
MariaItem4Cancel_at0:
    clc
    rts

; @original MariaStateSequence 6D:B8EA
; WHAT IT DOES: State $11, her pad sequence's move: her animation; at frame $46 with under $0C of its time left, she
; stands on a floor her column stands on, else falls (and the step goes on), the attack's outcome cleared either way;
; before that, the columns and a landing when she has footing.
; HOW: MariaAnimationTick; MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn and the JMP to MariaStand, or
; MariaToFall; MariaReadColumns, MariaHasNoFooting, MariaLandOnFloor.
; Entry: nothing. Exit: nothing its caller reads.
MariaStateSequence:
.a8
.i8
    CALL MariaAnimationTick
    lda OBJ_FRAME
    cmp #$46
    bne MariaStateSequence_at0
    lda OBJ_HURT_TIMER
    cmp #$0C
    bcs MariaStateSequence_at0
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcc MariaStateSequence_at1
    CALL MariaSolidUnderColumn
    bne MariaStateSequence_at1
    stz PlayerAttackKind
    JUMP MariaStand
MariaStateSequence_at1:
    stz PlayerAttackKind
    CALL MariaToFall
    inc OBJ_SUBSTATE
    rts
MariaStateSequence_at0:
    CALL MariaReadColumns
    CALL MariaHasNoFooting
    bcs MariaStateSequence_at2
    CALL MariaLandOnFloor
MariaStateSequence_at2:
    rts
