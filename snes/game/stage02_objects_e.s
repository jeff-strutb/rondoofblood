; Stage 2's (the overlay of sectors 051B-051F) object handlers: asm/rondo/object/stage02_objects_e.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). The words of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached through a doubled slot register put
; round the instructions that touch them (SLOT2*/YKEEP/XKEEP: A, X, Y and every flag come back as they were).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export LoadPieceBySlot051B, LoadPictureFrame0C_051B, EmitBubbles051B
.export BubbleRiseAndSway051B, PieceObjectInit051B, BitOfY051B
.export BreakPieceByHits051B, NegateSpeedIfFacingLeft051B, CopyFacingToY051B
.export PlaceAheadInY051B, StartEightState2WhenHit051B, FacePlayerByPlace051B

.segment "CODE"
.a8
.i8

; @disc load stage 2
; @disc bytes LoadPieceBySlot051BFrames 71:C85E 6
; @disc bytes LoadPieceBySlot051BXSpeeds 71:C864 12
; @disc bytes LoadPieceBySlot051BYSpeeds 71:C870 12
; @disc bytes BubbleRiseAndSway051BRows 71:C97C 2
; @disc bytes BubbleRiseAndSway051BMotion 71:CAE4 32
; @disc bytes BubbleRiseAndSway051BSwing 71:CB04 8
; @disc bytes BreakPieceByHits051BHits 70:B07E 128
; @disc bytes BreakPieceByHits051BTaken 70:B0DE 32
; @disc bytes List_CAD9 71:CAD9 11

; Mine: X := 2 * X (the slot doubled, old X on the stack) without losing A (SLOT2XK) or with A lost (SLOT2XF); the flags are kept by
; both. These reach ONE byte of a word (byte data); the words that carry are worked on as 16-bit. SLOT2F and YKEEP (slot.inc) are the same for Y := 2 * X; XKEEP puts X back.
.macro SLOT2XK
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
.endmacro
.macro SLOT2XF
    phx
    php
    txa
    asl a
    tax
    plp
.endmacro

; @original LoadPieceBySlot051B 71:C82A
; WHAT IT DOES: State 0 loads the record as sprite set 6, with the frame and speeds the tables give for this slot (from $10);
; later it falls ($C809).
; HOW: Tables by slot less $10. 16-bit: LoadPieceBySlot051BXSpeeds, OBJ_VX, LoadPieceBySlot051BYSpeeds, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadPieceBySlot051B:
.a8
.i8
    lda OBJ_STATE,x
    beq @out1
    JUMP FallAndClearBelow051B
@out1:
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    txa
    sec
    sbc #$10
    tay
    lda LoadPieceBySlot051BFrames,y
    sta OBJ_FRAME,x
    tya
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda LoadPieceBySlot051BXSpeeds,y
    sta OBJ_VX,x
    lda LoadPieceBySlot051BYSpeeds,y
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    rts

; @original LoadPictureFrame0C_051B 71:C87C
; WHAT IT DOES: State 0 loads the record as sprite set 6 frame $0C; later does nothing.
; HOW: Stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadPictureFrame0C_051B:
.a8
.i8
    lda OBJ_STATE,x
    bne LoadPictureFrame0C_051B_at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$0C
    sta OBJ_FRAME,x
    rts
LoadPictureFrame0C_051B_at0:
    rts

; @original EmitBubbles051B 71:C901
; WHAT IT DOES: State 0 loads the record and picks the first wait ($C909); later counts and emits ($C915).
; HOW: A branch by state.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). In state 0 it runs on into
; RandomTimer10.
EmitBubbles051B:
.a8
.i8
    lda OBJ_STATE,x
    beq @out2
    JUMP SpawnPointFromTables
@out2:
    CALL VecLoadObjectRecord

; @original BubbleRiseAndSway051B 71:C97E
; WHAT IT DOES: A bubble. State 0 loads it as sprite set 6 with a rise, drift and swing from tables and a life of $80-$FF. Then
; steps its list, rises, drifts left by its drift word and swings on the cosine; on the life's end it flickers
; (attribute bit 4) for $10 frames and goes. Off the first screen it goes; it also moves against the camera's
; horizontal speed times 64.
; HOW: Tables by start argument and count; two cosine speeds. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: BubbleRiseAndSway051BMotion, OBJ_VY, zTemp10, OBJ_X, zTemp00, SpriteFlipMask, OBJ_VX, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BubbleRiseAndSway051B:
.a8
.i8
    lda OBJ_STATE,x
    bne BubbleRiseAndSway051B_at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    ldy OBJ_START_ARG,x
    lda OBJ_PIECE_PLACE,x
    asl a
    asl a
    clc
    adc BubbleRiseAndSway051BRows,y
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda BubbleRiseAndSway051BMotion,y
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda BubbleRiseAndSway051BMotion+2,y
    sta OBJ_SWOOP_SPEED_LO,x
    lda BubbleRiseAndSway051BMotion+3,y
    sta OBJ_SWOOP_SPEED_HI,x
    lda OBJ_PIECE_PLACE,x
    asl a
    tay
    lda BubbleRiseAndSway051BSwing,y
    sta OBJ_WORK_J,x
    lda BubbleRiseAndSway051BSwing+1,y
    sta OBJ_WORK_K,x
    CALL VecNextRandom
    and #$7F
    clc
    adc #$80
    sta OBJ_PIECE_NEXT,x
    rts
BubbleRiseAndSway051B_at0:
    dec OBJ_PIECE_NEXT,x
    bne BubbleRiseAndSway051B_at2
    TST_KEEP $10, {OBJ_SPRITE_ATTR,x}
    beq BubbleRiseAndSway051B_at1
    JUMP VecClearObject
BubbleRiseAndSway051B_at1:
    lda #$10
    sta OBJ_PIECE_NEXT,x
    lda #$10
    ora OBJ_SPRITE_ATTR,x
    sta OBJ_SPRITE_ATTR,x
BubbleRiseAndSway051B_at2:
    rep #$20
.a16
    lda #.loword(List_CAD9)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocityY
    lda OBJ_X_FRAC,x
    clc
    adc OBJ_SWOOP_SPEED_LO,x
    sta OBJ_X_FRAC,x
    SLOT2F
    lda OBJ_SWOOP_SPEED_HI,x
    rep #$20
.a16
    and #$00FF
    ora #$FF00                  ; the whole part $FF00 plus the byte (the original's $FF)
    adc OBJ_X,y                 ; C the fraction's carry
    sta OBJ_X,y
    sep #$20
.a8
    YKEEP
    CALL VecApplyVelocityX
    lda OBJ_WORK_K,x
    xba
    lda OBJ_WORK_J,x
    rep #$20
.a16
    sta <zTemp00                ; the value word: OBJ_WORK_K over OBJ_WORK_J
    sep #$20
.a8
    lda OBJ_RAIN_COUNT,x
    CALL VecScaleByCosine
    SLOT2F
    rep #$20
.a16
    lda <SpriteFlipMask         ; the product's words zProduct1-2
    sta OBJ_VX,y
    sep #$20
.a8
    YKEEP
    CALL VecApplyVelocityX
    lda OBJ_RAIN_COUNT,x
    xba
    lda OBJ_FALL_LO,x
    rep #$20
.a16
    clc
    adc #$0200                  ; the counter word (OBJ_RAIN_COUNT over OBJ_FALL_LO) plus $0200
    sep #$20
.a8
    sta OBJ_FALL_LO,x
    xba
    sta OBJ_RAIN_COUNT,x
    lda OBJ_START_ARG,x
    bne BubbleRiseAndSway051B_at4
    SLOT2F
    rep #$20
.a16
    lda OBJ_Y,y
    ora OBJ_X,y
    and #$8000                  ; the sign of either
    sep #$20
.a8
    YKEEP
    beq BubbleRiseAndSway051B_at5
BubbleRiseAndSway051B_at3:
    JUMP VecClearObject
BubbleRiseAndSway051B_at4:
    SLOT2F
    rep #$20
.a16
    lda OBJ_Y,y
    and #$0100
    ora OBJ_X,y
    and #$8000
    sep #$20
.a8
    YKEEP
    bne BubbleRiseAndSway051B_at3
BubbleRiseAndSway051B_at5:
    lda ScrollSpeedX
    beq BubbleRiseAndSway051B_at7
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00                ; the fraction part: the speed's low two bits in the top
    lda ScrollSpeedX
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc BubbleRiseAndSway051B_at6
    ora #$FF00                  ; the speed sign extended
BubbleRiseAndSway051B_at6:
    cmp #$8000
    ror a
    cmp #$8000
    ror a                       ; and shifted right twice, keeping the sign
    sta <zTemp01                ; the whole part word zTemp01-02
    sep #$20
.a8
    lda OBJ_X_FRAC,x
    sec
    sbc <zTemp00
    sta OBJ_X_FRAC,x
    SLOT2F
    rep #$20
.a16
    lda OBJ_X,y
    sbc <zTemp01                ; C the fraction's borrow
    sta OBJ_X,y
    sep #$20
.a8
    YKEEP
BubbleRiseAndSway051B_at7:
    rts

; @original PieceObjectInit051B 71:CB0C
; WHAT IT DOES: State 0: unless zField8F has the bit OBJ_START_ARG picks (then the object is cleared), loads the record and draws
; the tile script its 16-byte piece record names, with the record's hit box. Later: breaks by hits ($CB4F).
; HOW: As the stage's other piece objects.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PieceObjectInit051B:
.a8
.i8
    lda OBJ_STATE,x
    bne BreakPieceByHits051B
    ldy OBJ_START_ARG,x
    jsr BitOfY051B
    and <zField8F
    beq PieceObjectInit051B_at0
    JUMP VecClearObject
PieceObjectInit051B_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_PIECE_PLACE,x
    tay
    lda BreakPieceByHits051BHits+1,y
    sta OBJ_HITBOX_HALF_W,x
    lda BreakPieceByHits051BHits+2,y
    sta OBJ_HITBOX_HALF_H,x
    lda BreakPieceByHits051BHits+3,y
    clc
    adc OBJ_PIECE_NEXT,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original BitOfY051B 71:CB44
; WHAT IT DOES: A with bit Y set.
; HOW: A shift loop.
; Entry: Y the bit number. Exit: A the mask (1 shifted left Y times); Y 0; Z and C set, N clear (the last CPY #0).
BitOfY051B:
.a8
.i8
    lda #$01
BitOfY051B_at0:
    cpy #$00
    beq BitOfY051B_at1
    asl a
    dey
    bra BitOfY051B_at0
BitOfY051B_at1:
    rts

; @original BreakPieceByHits051B 71:CB4F
; WHAT IT DOES: Redraws the piece's current tile script; a hit that the piece's table takes draws the next one, with sound $7F
; and debris, and moves by the piece's speeds. After the record's number of hits it sets its zField8F bit and becomes
; the record's kind, at rest.
; HOW: Piece records of 16 bytes by OBJ_PIECE_PLACE, a hit-type table at $B0DE. 16-bit: OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BreakPieceByHits051B:
.a8
.i8
    SLOT2F
    rep #$20
.a16
    lda OBJ_X,y
    ora OBJ_Y,y
    and #$FF00                  ; the high bytes of both, ORed
    sep #$20
.a8
    YKEEP
    beq BreakPieceByHits051B_at0
    ldy OBJ_PIECE_PLACE,x
    lda BreakPieceByHits051BHits+3,y
    clc
    adc OBJ_PIECE_NEXT,x
    ldy #$00
    CALL VecDrawTileScript
BreakPieceByHits051B_at0:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_PIECE_PLACE,x
    lda BreakPieceByHits051BHits+4,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda BreakPieceByHits051BTaken,y
    beq BreakPieceByHits051B_at1
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_PIECE_PLACE,x
    lda BreakPieceByHits051BHits+3,y
    clc
    adc OBJ_PIECE_NEXT,x
    inc a
    ldy #$00
    CALL VecDrawTileScript
    lda #$7F
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_PIECE_PLACE,x
    inc OBJ_PIECE_NEXT,x
    lda OBJ_PIECE_NEXT,x
    cmp BreakPieceByHits051BHits,y
    bcs BreakPieceByHits051B_at2
    lda OBJ_PIECE_NEXT,x
    dec a
    asl a
    clc
    adc OBJ_PIECE_PLACE,x
    tay
    SLOT2XF
    lda BreakPieceByHits051BHits+6,y
    sta OBJ_VX+1,x
    lda BreakPieceByHits051BHits+7,y
    sta OBJ_VY+1,x
    XKEEP
    CALL VecApplyVelocity
BreakPieceByHits051B_at1:
    rts
BreakPieceByHits051B_at2:
    ldy OBJ_START_ARG,x
    jsr BitOfY051B
    ora <zField8F
    sta <zField8F
    ldy OBJ_PIECE_PLACE,x
    lda BreakPieceByHits051BHits+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    SLOT2XK
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    XKEEP
    rts

; @original NegateSpeedIfFacingLeft051B 71:CEC1
; WHAT IT DOES: Facing left, negates the X speed.
; HOW: A 16-bit negation. Also 16-bit: OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; its callers set A and the flags again before reading them.
NegateSpeedIfFacingLeft051B:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    beq NegateSpeedIfFacingLeft051B_at0
    phy
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sec
    sbc OBJ_VX,y                ; the word negated
    sta OBJ_VX,y
    sep #$20
.a8
    ply
NegateSpeedIfFacingLeft051B_at0:
    rts

; @original CopyFacingToY051B 71:CEDF
; WHAT IT DOES: Gives slot Y this object's facing.
; HOW: One byte.
; Entry: X the object, Y the other. Exit: X and Y kept; its callers load A again.
CopyFacingToY051B:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    rts

; @original PlaceAheadInY051B 71:CEE6
; WHAT IT DOES: Gives slot Y this object's X plus zTemp00-01, taken the other way when facing left.
; HOW: The offset negated in place by facing. 16-bit: zTemp00, OBJ_X handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object, Y the other, zTemp00-01 the distance ahead. Exit: the other's new X high byte (A; N and Z from
; it, which its callers test); X and Y kept.
PlaceAheadInY051B:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    beq PlaceAheadInY051B_at0
    rep #$20
.a16
    lda #$0000
    sec
    sbc <zTemp00                ; zTemp00-01 negated as a word
    sta <zTemp00
    sep #$20
.a8
PlaceAheadInY051B_at0:
    phx
    phy
    rep #$30
.a16
.i16
    txa
    asl a
    tax
    tya
    asl a
    tay
    lda OBJ_X,x
    clc
    adc <zTemp00
    sta OBJ_X,y
    sep #$30
.a8
.i8
    ply
    plx
    xba                         ; A the other's new X high byte, N and Z from it
    rts

; @original StartEightState2WhenHit051B 71:CF11
; WHAT IT DOES: Under state 2, a hit records the event of slot $10, puts slots $10-$17 in state 2 and lets the camera scroll to
; screen 3.
; HOW: A loop over the eight.
; Entry: X the object. Exit: X kept (pushed and pulled); SetUpSegmentChain051B loads A again.
StartEightState2WhenHit051B:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$02
    bcs StartEightState2WhenHit051B_at1
    lda OBJ_HIT_STATUS,x
    and #$80
    beq StartEightState2WhenHit051B_at1
    phx
    ldx #$10
    CALL VecRecordObjectEvent
StartEightState2WhenHit051B_at0:
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    inx
    cpx #$18
    bne StartEightState2WhenHit051B_at0
    plx
    lda #$03
    sta ScrollXMaxHi
StartEightState2WhenHit051B_at1:
    rts

; @original FacePlayerByPlace051B 71:CF39
; WHAT IT DOES: Faces left when the object is right of the player: off the first screen to the right, or on it at the player's X
; low or more.
; HOW: X high, then X low against the player's.
; Entry: X the object. Exit: X kept; SetUpSegmentChain051B loads A again.
FacePlayerByPlace051B:
.a8
.i8
    SLOT2F
    lda OBJ_X+1,y
    YKEEP
    beq FacePlayerByPlace051B_at0
    bmi FacePlayerByPlace051B_at2
    bra FacePlayerByPlace051B_at1
FacePlayerByPlace051B_at0:
    SLOT2F
    lda OBJ_X,y
    YKEEP
    cmp OBJ_X
    bcc FacePlayerByPlace051B_at2
FacePlayerByPlace051B_at1:
    lda #$01
    sta OBJ_FACING_LEFT,x
    rts
FacePlayerByPlace051B_at2:
    stz OBJ_FACING_LEFT,x
    rts
