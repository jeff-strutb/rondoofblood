; @routine 0EBC:7E5 ChainHop0EBC
; @run 70:BFE5
; @stop BFFF
; WHAT IT DOES: State 2 hopping back to the left.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
TileReadVector0EBD = $8006 ; the tile read vector
SectionStepByRoute10BD = $843C ; scroll step and player step by route
SetUpScroll10BD = $88FB ; the section's scroll set-up
OverlaySetUp10BD = $ACDC ; a routine of the mapped overlay
ChainHop0EBC:
    lda #$02
    sta a:OBJ_STATE,x
    lda #$80
    sta a:OBJ_VY_LO,x
    lda #$FB
    sta a:OBJ_VY_HI,x
    lda #$80
    sta a:OBJ_VX_LO,x
    lda #$FF
    sta a:OBJ_VX_HI,x
    rts

; @routine 0EBD:66D LoadHanger0EBD
; @run 71:C66D
; @stop C69F
; WHAT IT DOES: Loads, plays its list and hangs under the previous slot.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadHanger0EBD:
    lda a:OBJ_STATE,x
    beq LoadHanger0EBD_at0
    jmp HangerLater0EBD
LoadHanger0EBD_at0:
    jsr VecLoadObjectRecord
    lda #$14
    sta a:OBJ_HITBOX_DY,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
    lda a:OBJ_LOOP_FLAGS,x
    ora #$01
    sta a:OBJ_LOOP_FLAGS,x
    lda #$67
    sta z:zTemp10
    lda #$C7
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_START_ARG,x
    beq PlaceUnderPrevious0EBD
    lda #$15
    sta a:OBJ_FRAME,x

; @routine 0EBD:69F PlaceUnderPrevious0EBD
; @run 71:C69F
; @stop C6C5
; WHAT IT DOES: Placed 16 dots under the previous slot.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
PlaceUnderPrevious0EBD:
    txa
    tay
    dey
    lda a:OBJ_X_LO,y
    clc
    adc #$00
    sta a:OBJ_X_LO,x
    lda a:OBJ_X_HI,y
    adc #$00
    sta a:OBJ_X_HI,x
    lda a:OBJ_Y_LO,y
    clc
    adc #$10
    sta a:OBJ_Y_LO,x
    lda a:OBJ_Y_HI,y
    adc #$00
    sta a:OBJ_Y_HI,x
    rts

; @routine 0EBD:6C5 HangerLater0EBD
; @run 71:C6C5
; @stop C714
; WHAT IT DOES: While the previous slot holds an object hangs under it, shedding pieces when struck; else HangerFalls0EBD.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HangerLater0EBDKinds = $C770 ; dropped kind by chance
HangerLater0EBD:
    dec a
    bne HangerFalls0EBD
    lda a:OBJ_KIND-1,x
    bne HangerLater0EBD_at0
    jmp VecClearObject
HangerLater0EBD_at0:
    bsr PlaceUnderPrevious0EBD
    lda a:OBJ_START_ARG,x
    beq HangerLater0EBD_at1
    rts
HangerLater0EBD_at1:
    lda #$67
    sta z:zTemp10
    lda #$C7
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_HIT_TAKEN,x
    beq LowerSlotInY20_0EBD+9
    cmp #$05
    bcc LowerSlotInY20_0EBD+9
    lda #$10
    sta a:OBJ_INVULN_TIMER,x
    jsr VecFindFreeSlotFrom20
    bcc LowerSlotInY20_0EBD+9
    sty z:zHitSlot
    jsr VecNextRandom
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda a:HangerLater0EBDKinds,y
    ldy z:zHitSlot
    jsr VecStartObjectAtPlace
    bsr LowerSlotInY20_0EBD
    jsr VecFindFreeSlotFrom50
    bcc LowerSlotInY20_0EBD+9
    lda #$9B
    jsr VecStartObjectAtPlace

; @routine 0EBD:71E HangerFalls0EBD
; @run 71:C71E
; @stop C767
; WHAT IT DOES: Falls to the floor under it; there leaves a kind $C7 in slot $48 and rests; off the screen it is cleared.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HangerFalls0EBD:
    lda a:OBJ_Y_HI,x
    cmp #$01
    bne HangerFalls0EBD_at0
    jmp VecClearObject
HangerFalls0EBD_at0:
    lda a:OBJ_X_LO,x
    sta z:zTemp00
    lda a:OBJ_X_HI,x
    sta z:zTemp01
    lda a:OBJ_Y_LO,x
    clc
    adc #$1C
    sta z:zTemp02
    lda a:OBJ_Y_HI,x
    adc #$00
    sta z:zTemp03
    jsr TileReadVector0EBD
    and #$01
    bne HangerFalls0EBD_at1
    jsr VecApplyGravity
    jmp VecApplyVelocityY
HangerFalls0EBD_at1:
    lda a:OBJ_Y_LO,x
    sec
    sbc z:zTemp02
    sta a:OBJ_Y_LO,x
    lda a:OBJ_KIND+72
    bne HangerFalls0EBD_at2
    ldy #$48
    jsr VecClearObjectInY
    lda #$C7
    jsr VecStartObjectAtPlace
HangerFalls0EBD_at2:
    rts

; @routine 0EBE:226 PacingDiver0EBE
; @run 71:CA26
; @stop CB0A
; WHAT IT DOES: Paces back and forth (hopping with argument 1); with argument 0 dives at a near player past the level's start.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
PacingDiver0EBEBoxes = $CB0A ; box offset by frame
PacingDiver0EBEPaces = $CB32 ; vx_hi by facing
PacingDiver0EBETurns = $CB34 ; turning vx_hi by facing
PacingDiver0EBEHops = $CB36 ; vy_hi by step
PacingDiver0EBEDives = $CB53 ; dive vx_hi by frame
PacingDiver0EBE:
    lda #$20
    sta z:zTemp10
    lda #$CB
    sta z:zTemp11
    lda a:OBJ_START_ARG,x
    bne PacingDiver0EBE_at0
    lda #$29
    sta z:zTemp10
    lda #$CB
    sta z:zTemp11
PacingDiver0EBE_at0:
    jsr VecStepObjectFrames
    bcc PacingDiver0EBE_at1
    lda a:OBJ_START_ARG,x
    beq PacingDiver0EBE_at2
    ldy a:OBJ_WORK_H,x
    lda a:PacingDiver0EBEHops,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    inc a:OBJ_WORK_H,x
    bra PacingDiver0EBE_at2
PacingDiver0EBE_at1:
    bne PacingDiver0EBE_at2
    lda #$41
    sta a:OBJ_FRAME,x
    ldy a:OBJ_FACING_LEFT,x
    lda a:PacingDiver0EBEPaces,y
    sta a:OBJ_VX_HI,x
    jsr VecApplyVelocityX
    lda a:OBJ_START_ARG,x
    beq PacingDiver0EBE_at2
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$05
    bcc PacingDiver0EBE_at2
    lda a:PacingDiver0EBETurns,y
    sta a:OBJ_VX_HI,x
    jsr VecApplyVelocityX
    lda #$78
    sta a:OBJ_Y_LO,x
    stz a:OBJ_WORK_G,x
    stz a:OBJ_WORK_H,x
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_FACING_LEFT,x
PacingDiver0EBE_at2:
    lda a:OBJ_FRAME,x
    sec
    sbc #$41
    asl a
    tay
    lda a:PacingDiver0EBEBoxes,y
    sta a:OBJ_HITBOX_DX,x
    lda a:PacingDiver0EBEBoxes+1,y
    sta a:OBJ_HITBOX_DY,x
    lda #$04
    sta a:OBJ_HITBOX_HALF_W,x
    lda #$0F
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:OBJ_START_ARG,x
    bne PacingDiver0EBE_at3
    jsr LevelXBefore150_0EBE
    bcs PacingDiver0EBE_at4
    jsr VecDistanceXToPlayer
    cmp #$30
    bcs PacingDiver0EBE_at3
    jsr VecNextRandom
    bcs PacingDiver0EBE_at3
PacingDiver0EBE_at4:
    lda a:OBJ_FRAME,x
    sec
    sbc #$41
    tay
    lda a:PacingDiver0EBEDives,y
    sta a:OBJ_VX_HI,x
    lda #$20
    sta a:OBJ_VY_HI,x
    lda a:OBJ_FACING_LEFT,x
    beq PacingDiver0EBE_at5
    jsr VecNegateVelocityX
PacingDiver0EBE_at5:
    jsr VecApplyVelocity
    stz a:OBJ_HITBOX_DX,x
    stz a:OBJ_HITBOX_DY,x
    lda #$08
    sta a:OBJ_HITBOX_HALF_W,x
    lda #$12
    sta a:OBJ_HITBOX_HALF_H,x
    lda #$22
    sta a:OBJ_FRAME,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    inc a:OBJ_SUBSTATE,x
PacingDiver0EBE_at3:
    rts

; @routine 0EBF:7BE AppearThenWalk0EBF
; @run 71:D7BE
; @stop D81A
; WHAT IT DOES: Stands (cleared when far off screen), then walks until OBJ_WORK_E and turns to the player with the state on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
AppearThenWalk0EBF:
    lda a:OBJ_SUBSTATE,x
    bne AppearThenWalk0EBF_at0
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    lda #$20
    sta a:OBJ_WORK_E,x
    inc a:OBJ_SUBSTATE,x
    lda a:OBJ_X_HI,x
    beq AppearThenWalk0EBF_at1
    bmi AppearThenWalk0EBF_at2
    lda a:OBJ_X_LO,x
    cmp #$40
    bcc AppearThenWalk0EBF_at3
    jmp VecClearObject
AppearThenWalk0EBF_at3:
    rts
AppearThenWalk0EBF_at2:
    lda a:OBJ_X_LO,x
    cmp #$C0
    bcs AppearThenWalk0EBF_at1
    jmp VecClearObject
AppearThenWalk0EBF_at1:
    rts
AppearThenWalk0EBF_at0:
    lda #$1A
    sta z:zTemp10
    lda #$D8
    sta z:zTemp11
    jsr VecStepObjectFrames
    dec a:OBJ_WORK_E,x
    bne AppearThenWalk0EBF_at4
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    lda #$40
    sta a:OBJ_WORK_E,x
    inc a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
AppearThenWalk0EBF_at4:
    jmp StopAtWall0EC0

; @routine 0ECC:2C6 DrawGlyph0ECC
; @run 74:DAC6
; @stop DB53
; WHAT IT DOES: Fetches the glyph whose code the pointer in zTemp00 holds from the system card and writes it to VRAM, thinned.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
DrawGlyph0ECCCells = $DB53 ; VRAM address by place
DrawGlyph0ECC:
    cly
    lda (zTemp00),y
    sta z:zBiosAh
    iny
    lda (zTemp00),y
    sta z:zBiosAl
    lda #$42
    sta z:zBiosBl
    lda #$3B
    sta z:zBiosBh
    lda #$01
    sta z:zBiosDh
    phx
    jsr BiosExGetfnt
    plx
    jsr VecSelectVramWriteAddress
    lda a:OBJ_WORK_D,x
    asl a
    tay
    lda a:DrawGlyph0ECCCells,y
    sta a:VDC_DATA_LO
    lda a:DrawGlyph0ECCCells+1,y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    stz a:StageMaskBuffer
    stz a:StageMaskBuffer+1
    phx
    clx
DrawGlyph0ECC_at0:
    lsr a:StageMaskBuffer,x
    ror a:StageMaskBuffer+1,x
    lsr a:StageMaskBuffer,x
    ror a:StageMaskBuffer+1,x
    lsr a:StageMaskBuffer,x
    ror a:StageMaskBuffer+1,x
    inx
    inx
    cpx #$20
    bne DrawGlyph0ECC_at0
    clx
DrawGlyph0ECC_at1:
    lda a:StageMaskBuffer+1,x
    sta a:VDC_DATA_LO
    lda a:StageMaskBuffer,x
    sta a:VDC_DATA_HI
    inx
    inx
    cpx #$20
    bne DrawGlyph0ECC_at1
    st1 #$00
    st2 #$00
    inx
    inx
DrawGlyph0ECC_at2:
    lda a:StageMaskBuffer-$22,x
    lsr a
    pha
    lda a:StageMaskBuffer-$21,x
    ror a
    sta a:VDC_DATA_LO
    pla
    sta a:VDC_DATA_HI
    inx
    inx
    cpx #$40
    bne DrawGlyph0ECC_at2
DrawGlyph0ECC_at3:
    st1 #$00
    st2 #$00
    inx
    inx
    cpx #$80
    bne DrawGlyph0ECC_at3
    plx
    rts

; @routine 10BD:513 NextSectionByRoute10BD
; @run 6B:8513
; @stop 85DB
; WHAT IT DOES: Moves to the next section or stage by the route in zField8C, with its sound or cry, and restarts the sub-mode.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
NextSectionByRoute10BD:
    lda z:zField8C
    dec a
    and #$01
    tay
    lda a:SectionStepByRoute10BD,y
    sta a:ScrollStepXHi
    stz a:ScrollStepXLo
    lda a:OBJ_X_LO
    clc
    adc a:SectionStepByRoute10BD+2,y
    sta a:OBJ_X_LO
    jsr MapThenFadeB10BD
    jsr StepScrollAndRunObjects
    lda a:ScrollXLo
    beq NextSectionByRoute10BD_at0
    rts
NextSectionByRoute10BD_at0:
    lda z:zField8C
    cmp #$07
    bcs NextSectionByRoute10BD_at1
    jsr StageSectionNext10BD
    sta z:zField86
    bra NextSectionByRoute10BD_at2
NextSectionByRoute10BD_at1:
    inc z:zField83
    lda z:zStage
    cmp #$83
    beq NextSectionByRoute10BD_at2
    cmp #$89
    beq NextSectionByRoute10BD_at2
    cmp #$0C
    beq NextSectionByRoute10BD_at3
    cmp #$8C
    beq NextSectionByRoute10BD_at4
    cmp #$8E
    beq NextSectionByRoute10BD_at2
    smb4 z:zField8E
    lda #$FE
    jsr VecSoundCommand
    bra NextSectionByRoute10BD_at2
NextSectionByRoute10BD_at3:
    lda z:zField92
    cmp #$04
    beq NextSectionByRoute10BD_at4
    lda #$1C
    clc
    adc z:zCharacter
    jsr VecAdpcmLoad
NextSectionByRoute10BD_at4:
    lda #$5B
    sta z:zFadeSound
    jsr VecSoundCommand
NextSectionByRoute10BD_at2:
    smb1 z:zField8E
    lda z:zField8C
    cmp #$07
    bcs NextSectionByRoute10BD_at5
    jsr StartStageListsR
NextSectionByRoute10BD_at5:
    jsr ExpandStageVramRunsR
    tai KernelZeros,ScrollXFrac,$0030
    tai KernelZeros,ScrollColumnBlocks,$0088
    lda z:zField8E
    pha
    jsr LoadStageEntryR
    pla
    sta z:zField8E
    lda z:zRasterEffect
    cmp #$0E
    beq NextSectionByRoute10BD_at6
    cmp #$0F
    bne NextSectionByRoute10BD_at7
NextSectionByRoute10BD_at6:
    jsr SetUpScroll10BD
    bra NextSectionByRoute10BD_at8
NextSectionByRoute10BD_at7:
    lda a:CameraMode
    cmp #$0D
    beq NextSectionByRoute10BD_at9
    cmp #$11
    bne NextSectionByRoute10BD_at8
NextSectionByRoute10BD_at9:
    jsr MapOverlayBank7
    jsr OverlaySetUp10BD
    jsr LoadStageEntryR
NextSectionByRoute10BD_at8:
    rmb1 z:zField8E
    lda z:zField8C
    cmp #$09
    bcs NextSectionByRoute10BD_at10
    cmp #$07
    bcs NextSectionByRoute10BD_at11
NextSectionByRoute10BD_at10:
    jsr SetUpStageObjectsR
NextSectionByRoute10BD_at11:
    stz z:zField8C
    stz z:zPaused
    lda #$01
    sta z:zGameSubMode
    rts

; @routine 10CB:4B3 HomeOnPointSpawning10CB
; @run 70:B4B3
; @stop B580
; WHAT IT DOES: Flies turning toward a point chosen at random now and then, spawning; a hit of 5 steps the state.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HomeOnPointSpawning10CBPoints = $B58B ; x and y words by choice
HomeOnPointSpawning10CB:
    lda #$80
    sta z:zTemp10
    lda #$B5
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcc HomeOnPointSpawning10CB_at0
    inc a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts
HomeOnPointSpawning10CB_at0:
    jsr SpawnInFreeSlotEvery30
    lda a:OBJ_WORK_K,x
    bne HomeOnPointSpawning10CB_at1
    jsr VecNextRandom
    and #$3F
    clc
    adc #$30
    sta a:OBJ_WORK_K,x
    jsr VecNextRandom
    and #$07
    sta a:OBJ_WORK_J,x
HomeOnPointSpawning10CB_at1:
    dec a:OBJ_WORK_K,x
    lda a:OBJ_WORK_I,x
    sta z:zTemp00
    lda a:OBJ_WORK_H,x
    sta z:zTemp01
    lda a:OBJ_WORK_G,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_J,x
    asl a
    asl a
    tay
    lda a:HomeOnPointSpawning10CBPoints,y
    sta z:zTemp08
    lda a:HomeOnPointSpawning10CBPoints+1,y
    sta z:zTemp09
    lda a:HomeOnPointSpawning10CBPoints+2,y
    sta z:zTemp0A
    lda a:HomeOnPointSpawning10CBPoints+3,y
    sta z:zTemp0B
    jsr VecAngleToPoint
    sta z:zTemp02
    lda #$04
    sta z:zTemp00
    lda a:OBJ_WORK_G,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$FC
    sta a:OBJ_WORK_G,x
    sec
    sbc z:zTemp02
    clc
    adc #$04
    cmp #$08
    bcs HomeOnPointSpawning10CB_at2
    lda a:OBJ_WORK_H,x
    cmp #$02
    bcc HomeOnPointSpawning10CB_at3
    lda a:OBJ_WORK_I,x
    cmp #$40
    bcc HomeOnPointSpawning10CB_at3
    lda #$02
    sta a:OBJ_WORK_H,x
    lda #$40
    sta a:OBJ_WORK_I,x
    rts
HomeOnPointSpawning10CB_at3:
    lda a:OBJ_WORK_I,x
    clc
    adc #$10
    sta a:OBJ_WORK_I,x
    lda a:OBJ_WORK_H,x
    adc #$00
    sta a:OBJ_WORK_H,x
HomeOnPointSpawning10CB_at5:
    rts
HomeOnPointSpawning10CB_at2:
    lda a:OBJ_WORK_H,x
    bne HomeOnPointSpawning10CB_at4
    lda a:OBJ_WORK_I,x
    cmp #$E0
    bcc HomeOnPointSpawning10CB_at5
HomeOnPointSpawning10CB_at4:
    lda a:OBJ_WORK_I,x
    sec
    sbc #$10
    sta a:OBJ_WORK_I,x
    lda a:OBJ_WORK_H,x
    sbc #$00
    sta a:OBJ_WORK_H,x
    rts
