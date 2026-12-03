; Stage 2's (the overlay of sectors 051B-051F) object handlers: asm/rondo/object/stage02_objects_f.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). The words of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are 16-bit accesses with the slot doubled in Y
; (or X) once per run of them.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export SetUpSegmentChain051B, SegmentChainFollow051B, HeadAttacks051B
.export StepHeadList051B, SpeedSwings051B, ThrowFromMouth051B
.export ThrowFromSlotPool051B, SetHeadHitBox051B, SetHeadHitBoxOpen051B
.export SegmentDies051B, ThrowRemains051B, BouncingShot051B
.export ClearOffFirstScreen051B, FallingShot051B, TerrainAtPlace051B
.export WobblingShot051B

.segment "CODE"
.a8
.i8

; @disc load stage 2
; @disc bytes SetUpSegmentChain051BPieces 71:CE67 8
; @disc bytes SetUpSegmentChain051BFrames 71:CE6F 48
; @disc ptrs StepHeadList051BLists 71:CEBB 3
; @disc bytes SegmentDies051BWaits 71:D2A6 8
; @disc bytes SegmentDies051BKinds 71:D2AE 8
; @disc bytes SegmentDies051BSounds 71:D2D6 8
; @disc bytes ThrowRemains051BPlaces 71:D2B6 32
; @disc bytes WobblingShot051BList 71:CE9F 5
; @disc bytes WobblingShot051BDrift 71:D386 8
; @disc bytes List_CEA4 71:CEA4 23

; @original SetUpSegmentChain051B 71:CF54
; WHAT IT DOES: The eight segments in slots $10-$17. First checks for the hit that starts them ($CF11); in state 0, slot $10
; copies itself as kind $35 into slots $11-$17, each loads its record, takes its hit box (slot $10), flip, facing,
; piece number and frame; slot $17 gets $10 health. Later states run $CFE6.
; HOW: ClearObject and a copy of the place per slot: the place's two words are 16-bit copies (zTemp00-01 X, zTemp02-03 Y);
; their A, N, Z are dead (a load or compare follows); Y is free.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SetUpSegmentChain051B:
.a8
.i8
    CALL StartEightState2WhenHit051B
    lda OBJ_STATE,x
    beq SetUpSegmentChain051B_at0
    jmp SegmentChainFollow051B
SetUpSegmentChain051B_at0:
    cpx #$10
    bne SetUpSegmentChain051B_at2
    lda #$03
    sta <zRasterStage
    phx
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    sta <zTemp00
    lda OBJ_Y,y
    sta <zTemp02
    sep #$20
    .a8
SetUpSegmentChain051B_at1:
    inx
    CALL VecClearObject
    lda #$35
    sta OBJ_KIND,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zTemp00
    sta OBJ_X,y
    lda <zTemp02
    sta OBJ_Y,y
    sep #$20
    .a8
    cpx #$17
    bne SetUpSegmentChain051B_at1
    plx
SetUpSegmentChain051B_at2:
    CALL VecLoadObjectRecord
    cpx #$10
    bne SetUpSegmentChain051B_at3
    lda #$10
    sta OBJ_HITBOX_HALF_W,x
    lda #$16
    sta OBJ_HITBOX_HALF_H,x
    lda #$EC
    sta OBJ_HITBOX_DY,x
    lda #$10
    sta OBJ_HITBOX_DY,x
SetUpSegmentChain051B_at3:
    lda #$80
    sta OBJ_SPRITE_FLIP,x
    CALL FacePlayerByPlace051B
    txa
    sec
    sbc #$10
    tay
    lda SetUpSegmentChain051BPieces,y
    sta OBJ_PIECE_PLACE,x
    lda #$00
    sta OBJ_SWOOP_SPEED_HI,x
    lda #$01
    sta OBJ_SWOOP_SPEED_LO,x
    lda SetUpSegmentChain051BFrames,y
    sta OBJ_FRAME,x
    cpx #$17
    beq SetUpSegmentChain051B_at4
    rts
SetUpSegmentChain051B_at4:
    lda #$10
    sta OBJ_HEALTH,x
    rts

; @original SegmentChainFollow051B 71:CFE6
; WHAT IT DOES: State 1: the last segment runs the head's moves ($D0A8). Every segment moves, then places the next segment
; at the cosine and sine of its angle from it, less the camera's movement, and swings its angle between $A0 and $F0
; either way. Later states go to $D1BF.
; HOW: SetVelocityFromAngle into the next slot; the next slot's X and Y are one 16-bit add each of this slot's place and the
; sign-extended scroll speed (built as words in zTemp00-03; A, N, Z dead: a load follows). The swing speed and angle are
; byte arrays (not words), left as bytes.
; Entry: X the object, A its state (SetUpSegmentChain051B's load of it). Exit: X kept; no caller reads more (it ends an
; object's handler).
SegmentChainFollow051B:
.a8
.i8
    dec a
    beq SegmentChainFollow051B_at0
    jmp SegmentDies051B
SegmentChainFollow051B_at0:
    cpx #$17
    bne SegmentChainFollow051B_at1
    jsr HeadAttacks051B
SegmentChainFollow051B_at1:
    CALL NegateSpeedIfFacingLeft051B
    CALL VecApplyVelocityX
    CALL VecApplyVelocityY
    lda #$00
    sta <zTemp00
    lda #$08
    sta <zTemp01
    lda OBJ_PIECE_PLACE,x
    inx
    CALL VecSetVelocityFromAngle
    dex
    lda ScrollSpeedX            ; the signed speeds as words: zTemp00-01 X's, zTemp02-03 Y's
    sta <zTemp00
    stz <zTemp01
    bpl SegmentChainFollow051B_at2
    dec <zTemp01
SegmentChainFollow051B_at2:
    lda ScrollSpeedY
    sta <zTemp02
    stz <zTemp03
    bpl SegmentChainFollow051B_at3
    dec <zTemp03
SegmentChainFollow051B_at3:
    lda OBJ_X_FRAC,x
    sta OBJ_X_FRAC+1,x
    lda OBJ_Y_FRAC,x
    sta OBJ_Y_FRAC+1,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zTemp00
    clc
    adc OBJ_X,y
    sta OBJ_X+2,y
    lda <zTemp02
    clc
    adc OBJ_Y,y
    sta OBJ_Y+2,y
    sep #$20
    .a8
    lda OBJ_SWOOP_SPEED_LO,x
    bmi SegmentChainFollow051B_at7
    lda OBJ_SWOOP_SPEED_HI,x
    clc
    adc OBJ_PIECE_NEXT,x
    sta OBJ_PIECE_NEXT,x
    lda OBJ_SWOOP_SPEED_LO,x
    clc
    adc OBJ_PIECE_PLACE,x
    sta OBJ_PIECE_PLACE,x
    cmp #$F0
    bcs SegmentChainFollow051B_at4
    rts
SegmentChainFollow051B_at4:
    lda #$F0
SegmentChainFollow051B_at5:
    sta OBJ_PIECE_PLACE,x
    stz OBJ_PIECE_NEXT,x
    lda OBJ_SWOOP_SPEED_LO,x
    eor #$FF
    sta OBJ_SWOOP_SPEED_LO,x
    lda OBJ_SWOOP_SPEED_HI,x
    eor #$FF
    inc a
    sta OBJ_SWOOP_SPEED_HI,x
    bne SegmentChainFollow051B_at6
    inc OBJ_SWOOP_SPEED_LO,x
SegmentChainFollow051B_at6:
    rts
SegmentChainFollow051B_at7:
    lda OBJ_SWOOP_SPEED_HI,x
    clc
    adc OBJ_PIECE_NEXT,x
    sta OBJ_PIECE_NEXT,x
    lda OBJ_SWOOP_SPEED_LO,x
    clc
    adc OBJ_PIECE_PLACE,x
    sta OBJ_PIECE_PLACE,x
    cmp #$A0
    bcc SegmentChainFollow051B_at8
    rts
SegmentChainFollow051B_at8:
    lda #$A0
    bra SegmentChainFollow051B_at5

; @original HeadAttacks051B 71:D0A8
; WHAT IT DOES: The head. Substate 0: its box ($D195) and list; when the list ends throws ($D12A); under 8 health moves on with
; list OBJ_FALL_LO 1. Substate 1: steps that list and turns the swings about ($D105). Substate 2: its wider box
; ($D1AA) and list, throwing again ($D158) when the animation timer is 7.
; HOW: Branches by substate.
; Entry: X the object (the chain's last segment). Exit: X kept; SegmentChainFollow051B reads no register after it.
HeadAttacks051B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    beq HeadAttacks051B_at1
    dec a
    beq HeadAttacks051B_at4
    jsr SetHeadHitBoxOpen051B
    jsr StepHeadList051B
    lda OBJ_ANIM_TIMER,x
    cmp #$07
    bne HeadAttacks051B_at0
    jsr ThrowFromSlotPool051B
HeadAttacks051B_at0:
    rts
HeadAttacks051B_at1:
    jsr SetHeadHitBox051B
    jsr StepHeadList051B
    bne HeadAttacks051B_at2
    jsr ThrowFromMouth051B
HeadAttacks051B_at2:
    lda OBJ_HEALTH,x
    cmp #$08
    bcs HeadAttacks051B_at3
    inc OBJ_FALL_LO,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
HeadAttacks051B_at3:
    rts
HeadAttacks051B_at4:
    jsr StepHeadList051B
    bne HeadAttacks051B_at5
    inc OBJ_FALL_LO,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    jsr SpeedSwings051B
    inc OBJ_SUBSTATE,x
HeadAttacks051B_at5:
    rts

; @original StepHeadList051B 71:D0F2
; WHAT IT DOES: Steps the list OBJ_FALL_LO picks from the table at $CEBB.
; HOW: StepObjectFrames.
; Entry: X the object. Exit: the step (Z the list ended, C the frame changed); HeadAttacks051B tests only those.
StepHeadList051B:
.a8
.i8
    lda OBJ_FALL_LO,x
    asl a
    tay
    lda StepHeadList051BLists,y
    sta <zTemp10
    lda StepHeadList051BLists+1,y
    sta <zTemp11
    CALL VecStepObjectFrames
    rts

; @original SpeedSwings051B 71:D105
; WHAT IT DOES: Gives slots $10-$17 a new swing speed: $01C0 for those swinging forward, $FE40 for those swinging back.
; HOW: A loop over the eight.
; Entry: X the object. Exit: X kept (pushed and pulled); HeadAttacks051B reads no register after it.
SpeedSwings051B:
.a8
.i8
    phx
    ldx #$10
SpeedSwings051B_at0:
    lda OBJ_SWOOP_SPEED_LO,x
    bmi SpeedSwings051B_at1
    lda #$C0
    sta OBJ_SWOOP_SPEED_HI,x
    lda #$01
    sta OBJ_SWOOP_SPEED_LO,x
    bra SpeedSwings051B_at2
SpeedSwings051B_at1:
    lda #$40
    sta OBJ_SWOOP_SPEED_HI,x
    lda #$FE
    sta OBJ_SWOOP_SPEED_LO,x
SpeedSwings051B_at2:
    inx
    cpx #$18
    bne SpeedSwings051B_at0
    plx
    rts

; @original ThrowFromMouth051B 71:D12A
; WHAT IT DOES: Starts a kind $3A object $28 ahead and 6 above, in a free slot from $30 on screen.
; HOW: FindFreeSlotFrom30, CopyFacingToY051B, PlaceAheadInY051B; Y the owner's less 6 is one 16-bit add (-6 sign-extended).
; Z is the original's (the new Y's high byte: XBA after the 16-bit run, which brings it to A and sets N Z from it).
; Entry: X the object. Exit: X kept; HeadAttacks051B reads no register after it.
ThrowFromMouth051B:
.a8
.i8
    CALL VecFindFreeSlotFrom30
    bcc ThrowFromMouth051B_at0
    CALL CopyFacingToY051B
    lda #$28
    sta <zTemp00
    lda #$00
    sta <zTemp01
    CALL PlaceAheadInY051B
    bne ThrowFromMouth051B_at0
    phx
    phy
    txa
    asl a
    tax
    tya
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_Y,x
    clc
    adc #$FFFA
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    plx
    xba
    bne ThrowFromMouth051B_at0
    lda #$3A
    sta OBJ_KIND,y
ThrowFromMouth051B_at0:
    rts

; @original ThrowFromSlotPool051B 71:D158
; WHAT IT DOES: Takes the first empty slot of $19-$28, clears it and starts a kind $3B object $0C ahead, on screen.
; HOW: As ThrowFromMouth051B: the owner's Y is one 16-bit add of 0, Z the new Y's high byte (XBA).
; Entry: X the object. Exit: X kept; HeadAttacks051B reads no register after it.
ThrowFromSlotPool051B:
.a8
.i8
    ldy #$19
ThrowFromSlotPool051B_at0:
    lda OBJ_KIND,y
    beq ThrowFromSlotPool051B_at1
    iny
    cpy #$29
    bne ThrowFromSlotPool051B_at0
    rts
ThrowFromSlotPool051B_at1:
    phx
    SXY_KEEP
    CALL VecClearObject
    SXY_KEEP
    plx
    CALL CopyFacingToY051B
    lda #$0C
    sta <zTemp00
    lda #$00
    sta <zTemp01
    CALL PlaceAheadInY051B
    bne ThrowFromSlotPool051B_at2
    phx
    phy
    txa
    asl a
    tax
    tya
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_Y,x
    clc
    adc #$0000
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    plx
    xba
    bne ThrowFromSlotPool051B_at2
    lda #$3B
    sta OBJ_KIND,y
ThrowFromSlotPool051B_at2:
    rts

; @original SetHeadHitBox051B 71:D195
; WHAT IT DOES: The head's hit box: half size $14 by $0C, offset $14, 0.
; HOW: Four stores.
; Entry: X the object. Exit: X kept; HeadAttacks051B reads no register after it.
SetHeadHitBox051B:
.a8
.i8
    lda #$14
    sta OBJ_HITBOX_HALF_W,x
    lda #$0C
    sta OBJ_HITBOX_HALF_H,x
    lda #$14
    sta OBJ_HITBOX_DX,x
    lda #$00
    sta OBJ_HITBOX_DY,x
    rts

; @original SetHeadHitBoxOpen051B 71:D1AA
; WHAT IT DOES: The head's open-mouth hit box: half size $14 by $14, offset $14, 0.
; HOW: Four stores.
; Entry: X the object. Exit: X kept; HeadAttacks051B reads no register after it.
SetHeadHitBoxOpen051B:
.a8
.i8
    lda #$14
    sta OBJ_HITBOX_HALF_W,x
    lda #$14
    sta OBJ_HITBOX_HALF_H,x
    lda #$14
    sta OBJ_HITBOX_DX,x
    lda #$00
    sta OBJ_HITBOX_DY,x
    rts

; @original SegmentDies051B 71:D1BF
; WHAT IT DOES: Substate 0: no hit box or loop flag bit 0, a wait by segment, attribute bit 4. Then, the wait over, slot $10
; throws the pieces ($D239); another (on screen with its sound) is cleared but for its place and becomes the
; segment's debris kind.
; HOW: Tables by segment; the place's two words kept on the stack (16-bit pushes) across ClearObject; the high byte of X
; alone tested as a byte; Y free.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SegmentDies051B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne SegmentDies051B_at0
    stz OBJ_HITBOX_ON,x
    lda OBJ_LOOP_FLAGS,x
    and #$FE
    sta OBJ_LOOP_FLAGS,x
    txa
    sec
    sbc #$10
    tay
    lda SegmentDies051BWaits,y
    sta OBJ_ANIM_TIMER,x
    lda #$10
    ora OBJ_SPRITE_ATTR,x
    sta OBJ_SPRITE_ATTR,x
    inc OBJ_SUBSTATE,x
    rts
SegmentDies051B_at0:
    lda OBJ_ANIM_TIMER,x
    beq SegmentDies051B_at1
    dec OBJ_ANIM_TIMER,x
    beq SegmentDies051B_at1
    rts
SegmentDies051B_at1:
    cpx #$10
    bne @far4
    jmp ThrowRemains051B
@far4:
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne SegmentDies051B_at2
    txa
    sec
    sbc #$10
    tay
    lda SegmentDies051BSounds,y
    CALL VecSoundCommand
SegmentDies051B_at2:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    pha
    lda OBJ_Y,y
    pha
    sep #$20
    .a8
    CALL VecClearObject
    txa
    asl a
    tay
    rep #$20
    .a16
    pla
    sta OBJ_Y,y
    pla
    sta OBJ_X,y
    sep #$20
    .a8
    txa
    sec
    sbc #$10
    tay
    lda SegmentDies051BKinds,y
    sta OBJ_KIND,x
    lda #$80
    sta OBJ_SPRITE_FLIP,x
    rts

; @original ThrowRemains051B 71:D239
; WHAT IT DOES: Every fourth frame starts a kind $9E piece at one of eight places around it, sound $15; after eight, clears itself.
; HOW: A table of offset words indexed by OBJ_WORK_K; the new piece's X and Y are 16-bit copies of the table's words, then
; one 16-bit add each of the owner's place (A, N, Z, C dead: a load follows); Y free.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ThrowRemains051B:
.a8
.i8
    lda OBJ_RAIN_COUNT,x
    cmp #$08
    bne ThrowRemains051B_at0
    JUMP VecClearObject
ThrowRemains051B_at0:
    TST_KEEP $03, <zWaveCounter
    beq @far3
    jmp ThrowRemains051B_at1
@far3:
    CALL VecFindFreeSlotFrom30
    bcs @far2
    jmp ThrowRemains051B_at1
@far2:
    phx
    lda #$9E
    sta OBJ_KIND,y
    lda #$80
    sta OBJ_SPRITE_FLIP,y
    lda OBJ_RAIN_COUNT,x
    asl a
    asl a
    tax
    tya
    asl a
    tay
    rep #$20
    .a16
    lda ThrowRemains051BPlaces,x
    sta OBJ_X,y
    lda ThrowRemains051BPlaces+2,x
    sta OBJ_Y,y
    sep #$20
    .a8
    plx
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X,x
    clc
    adc OBJ_X,y
    sta OBJ_X,y
    lda OBJ_Y,x
    clc
    adc OBJ_Y,y
    sta OBJ_Y,y
    sep #$20
    .a8
    plx
    lda #$15
    CALL VecSoundCommand
    inc OBJ_RAIN_COUNT,x
ThrowRemains051B_at1:
    rts

; @original BouncingShot051B 71:D2DE
; WHAT IT DOES: State 0 loads it flying at 4 the facing way. State 1, at terrain ($D367), turns it to rise away slowly; else it
; flies falling by 9 and is cleared off the first screen. Later it falls by $18 ($D34E).
; HOW: Branches by state; OBJ_VX and OBJ_VY are 16-bit stores and one 16-bit add (A, N, Z, C dead: ClearOffFirstScreen051B
; loads next); Y free.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BouncingShot051B:
.a8
.i8
    lda OBJ_STATE,x
    bne BouncingShot051B_at0
    CALL VecLoadObjectRecord
    lda #$80
    sta OBJ_SPRITE_FLIP,x
    lda #$19
    sta OBJ_FRAME,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0400
    sta OBJ_VX,y
    sep #$20
    .a8
    CALL NegateSpeedIfFacingLeft051B
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
    .a8
    rts
BouncingShot051B_at0:
    dec a
    beq @far1
    jmp FallingShot051B
@far1:
    jsr TerrainAtPlace051B
    bcc BouncingShot051B_at1
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FF00
    sta OBJ_VX,y
    sep #$20
    .a8
    CALL NegateSpeedIfFacingLeft051B
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FF00
    sta OBJ_VY,y
    sep #$20
    .a8
    inc OBJ_STATE,x
    rts
BouncingShot051B_at1:
    CALL VecApplyVelocityX
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0009
    sta OBJ_VY,y
    sep #$20
    .a8

; @original ClearOffFirstScreen051B 71:D342
; WHAT IT DOES: Clears the object once X or Y is off the first screen.
; HOW: The high bytes together (byte accesses to the high bytes of the two words; Y free).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ClearOffFirstScreen051B:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    ora OBJ_X+1,y
    bne ClearOffFirstScreen051B_at0
    rts
ClearOffFirstScreen051B_at0:
    JUMP VecClearObject

; @original FallingShot051B 71:D34E
; WHAT IT DOES: Moves, falls by $18 and is cleared off the first screen.
; HOW: Into ClearOffFirstScreen051B; OBJ_VY one 16-bit add (A, N, Z, C dead: ClearOffFirstScreen051B loads next).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallingShot051B:
.a8
.i8
    CALL VecApplyVelocityX
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0018
    sta OBJ_VY,y
    sep #$20
    .a8
    bra ClearOffFirstScreen051B

; @original TerrainAtPlace051B 71:D367
; WHAT IT DOES: Carry set when the terrain at the object's place has bit 0 or 1.
; HOW: TerrainTileRead at X zTemp00-01, Y zTemp02-03: two 16-bit copies (A is not an input of TerrainTileRead; Y free).
; Entry: X the object. Exit: true (C set) when the terrain at its place has bit 0 or 1; BouncingShot051B tests only C.
TerrainAtPlace051B:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    sta <zTemp00
    lda OBJ_Y,y
    sta <zTemp02
    sep #$20
    .a8
    CALL TerrainTileRead
    and #$03
    bne TerrainAtPlace051B_at0
    clc
    rts
TerrainAtPlace051B_at0:
    sec
    rts

; @original WobblingShot051B 71:D38E
; WHAT IT DOES: A shot at 1 the facing way, drifting up or down by slot and wobbling on a sine; cleared at terrain or off screen.
; HOW: Tables by slot's low bits; ScaleBySine of a stepping angle; OBJ_VX set by one 16-bit store, OBJ_Y gets the drift word with
; the carry of the fraction add into one 16-bit adc (zTemp00-01 the sign-extended drift), OBJ_VY the product word
; (SpriteFlipMask, zPlaneRowsLeft: $14-$15) in one 16-bit copy; the place copied to zTemp00-03 by 16-bit copies; Y free.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WobblingShot051B:
.a8
.i8
    lda OBJ_STATE,x
    bne WobblingShot051B_at0
    CALL VecLoadObjectRecord
    lda #$80
    sta OBJ_SPRITE_FLIP,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0100
    sta OBJ_VX,y
    sep #$20
    .a8
    CALL NegateSpeedIfFacingLeft051B
    txa
    and #$03
    asl a
    tay
    lda WobblingShot051BDrift,y
    sta OBJ_PIECE_NEXT,x
    lda WobblingShot051BDrift+1,y
    sta OBJ_PIECE_PLACE,x
    CALL VecNextRandom
    sta OBJ_SWOOP_SPEED_HI,x
    rts
WobblingShot051B_at0:
    lda #<WobblingShot051BList
    sta <zTemp10
    lda #>WobblingShot051BList
    sta <zTemp11
    CALL VecStepObjectFrames
    CALL VecApplyVelocityX
    lda OBJ_PIECE_PLACE,x       ; the signed drift as a word in zTemp00-01
    sta <zTemp00
    stz <zTemp01
    bpl WobblingShot051B_at1
    dec <zTemp01
WobblingShot051B_at1:
    txa
    asl a
    tay
    lda OBJ_Y_FRAC,x
    clc
    adc OBJ_PIECE_NEXT,x
    sta OBJ_Y_FRAC,x
    rep #$20
    .a16
    lda <zTemp00
    adc OBJ_Y,y
    sta OBJ_Y,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    lda #$30
    sta <zTemp00
    lda #$00
    sta <zTemp01
    lda OBJ_SWOOP_SPEED_HI,x
    CALL VecScaleBySine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <SpriteFlipMask
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    lda OBJ_SWOOP_SPEED_LO,x
    clc
    adc #$80
    sta OBJ_SWOOP_SPEED_LO,x
    lda OBJ_SWOOP_SPEED_HI,x
    clc
    adc #$02
    sta OBJ_SWOOP_SPEED_HI,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    sta <zTemp00
    lda OBJ_Y,y
    sta <zTemp02
    sep #$20
    .a8
    CALL TerrainTileRead
    and #$03
    bne WobblingShot051B_at2
    jmp ClearOffFirstScreen051B
WobblingShot051B_at2:
    JUMP VecClearObject
