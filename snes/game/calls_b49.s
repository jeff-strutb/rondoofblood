; asm/rondo/object/calls_b49.s converted for the SA-1: object routines of the stage overlays (see each routine's header).
; Conventions: snes/game/CONVENTIONS.md; macros: huc.inc, slot.inc, batch1.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export ChainHop0EBC, LoadHanger0EBD, PlaceUnderPrevious0EBD, HangerLater0EBD, HangerFalls0EBD, PacingDiver0EBE
.export AppearThenWalk0EBF, NextSectionByRoute10BD, HomeOnPointSpawning10CB, SetUpScroll10BD

.segment "CODE"
.a8
.i8

; @original ChainHop0EBC 70:BFE5
; WHAT IT DOES: State 2 hopping back to the left.
; HOW: The calls in turn.
; PORT: the slot's words with the slot doubled in X or Y.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: no caller reads a register after it.
ChainHop0EBC:
.a8
.i8
    lda #$02
    sta OBJ_STATE,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FB80
    sta OBJ_VY,y
    lda #$FF80
    sta OBJ_VX,y
    sep #$20
    .a8
    rts

; @original LoadHanger0EBD 71:C66D
; WHAT IT DOES: Loads, plays its list and hangs under the previous slot.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes List_0EBD_C767 71:C767 9
LoadHanger0EBD:
.a8
.i8
    lda OBJ_STATE,x
    beq @at0
    jmp HangerLater0EBD
@at0:
    CALL VecLoadObjectRecord
    lda #$14
    sta OBJ_HITBOX_DY,x
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda OBJ_LOOP_FLAGS,x
    ora #$01
    sta OBJ_LOOP_FLAGS,x
    rep #$20
    .a16
    lda #.loword(List_0EBD_C767)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_START_ARG,x
    beq PlaceUnderPrevious0EBD
    lda #$15
    sta OBJ_FRAME,x

; @original PlaceUnderPrevious0EBD 71:C69F
; WHAT IT DOES: Placed 16 dots under the previous slot.
; HOW: The calls in turn.
; PORT: the slot's words with the slot doubled in X or Y.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: no caller reads a register after it.
PlaceUnderPrevious0EBD:
.a8
.i8
    txa
    tay
    dey
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X-2,x
    sta OBJ_X,x
    clc
    lda OBJ_Y-2,x
    adc #$0010
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    rts

; @original HangerLater0EBD 71:C6C5
; WHAT IT DOES: While the previous slot holds an object hangs under it, shedding pieces when struck; else HangerFalls0EBD.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object, A the state. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes HangerLater0EBDKinds 71:C770 16
HangerLater0EBD:
.a8
.i8
    dec a
    bne HangerFalls0EBD
    lda OBJ_KIND-1,x
    bne @at0
    JUMP VecClearObject
@at0:
    jsr PlaceUnderPrevious0EBD
    lda OBJ_START_ARG,x
    beq @at1
    rts
@at1:
    rep #$20
    .a16
    lda #.loword(List_0EBD_C767)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_HIT_TAKEN,x
    beq @ret                    ; the original's LowerSlotInY20_0EBD+9: an rts
    cmp #$05
    bcc @ret                    ; the original's LowerSlotInY20_0EBD+9: an rts
    lda #$10
    sta OBJ_INVULN_TIMER,x
    CALL VecFindFreeSlotFrom20
    bcc @ret                    ; the original's LowerSlotInY20_0EBD+9: an rts
    sty <zHitSlot
    CALL VecNextRandom
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda HangerLater0EBDKinds,y
    ldy <zHitSlot
    CALL VecStartObjectAtPlace
    CALL LowerSlotInY20_0EBD
    CALL VecFindFreeSlotFrom50
    bcc @ret                    ; the original's LowerSlotInY20_0EBD+9: an rts
    lda #$9B
    CALL VecStartObjectAtPlace
    JUMP LowerSlotInY20_0EBD        ; falls on into the next routine of the overlay
@ret:
    rts

; @original HangerFalls0EBD 71:C71E
; WHAT IT DOES: Falls to the floor under it; there leaves a kind $C7 in slot $48 and rests; off the screen it is cleared.
; HOW: The calls in turn.
; PORT: the slot's words with the slot doubled in X or Y; routines of other files by CALL and JUMP.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: no caller reads a register after it.
HangerFalls0EBD:
.a8
.i8
    phx
    txa
    asl a
    tax
    lda OBJ_Y+1,x
    plx
    cmp #$01
    bne @at0
    JUMP VecClearObject
@at0:
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X,x
    sta <zTemp00
    clc
    lda OBJ_Y,x
    adc #$001C
    sta <zTemp02
    sep #$20
    .a8
    plx
    CALL TileReadVector0EBD
    and #$01
    bne @at1
    CALL VecApplyGravity
    JUMP VecApplyVelocityY
@at1:
    phx
    txa
    asl a
    tax
    lda OBJ_Y,x
    sec
    sbc <zTemp02
    sta OBJ_Y,x
    plx
    lda OBJ_KIND+72
    bne @at2
    ldy #$48
    CALL VecClearObjectInY
    lda #$C7
    CALL VecStartObjectAtPlace
@at2:
    rts

; @original PacingDiver0EBE 71:CA26
; WHAT IT DOES: Paces back and forth (hopping with argument 1); with argument 0 dives at a near player past the level's start.
; HOW: The calls in turn.
; PORT: the slot's words with the slot doubled in X or Y; routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes PacingDiver0EBEBoxes 71:CB0A 8
; @disc load stage 9
; @disc bytes PacingDiver0EBEPaces 71:CB32 37 at=PacingDiver0EBETurns:2,PacingDiver0EBEHops:4,PacingDiver0EBEDives:33
; @disc load stage 9
; @disc bytes List_0EBE_CB29 71:CB29 9
PacingDiver0EBE:
.a8
.i8
    rep #$20
    .a16
    lda #.loword((((>List_0EBE_CB29)<<8)|$20))
    sta <zTemp10
    sep #$20
    .a8
    lda OBJ_START_ARG,x
    bne @at0
    rep #$20
    .a16
    lda #.loword(($CB00|(<List_0EBE_CB29)))
    sta <zTemp10
    sep #$20
    .a8
@at0:
    CALL VecStepObjectFrames
    bcc @at1
    lda OBJ_START_ARG,x
    bne :+
    jmp @at2
:
    ldy OBJ_WORK_H,x
    lda PacingDiver0EBEHops,y
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocityY
    inc OBJ_WORK_H,x
    bra @at2
@at1:
    bne @at2
    lda #$41
    sta OBJ_FRAME,x
    ldy OBJ_FACING_LEFT,x
    lda PacingDiver0EBEPaces,y
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    plx
    CALL VecApplyVelocityX
    lda OBJ_START_ARG,x
    beq @at2
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$05
    bcc @at2
    lda PacingDiver0EBETurns,y
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    plx
    CALL VecApplyVelocityX
    lda #$78
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_Y,x
    plx
    stz OBJ_WORK_G,x
    stz OBJ_WORK_H,x
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_FACING_LEFT,x
@at2:
    lda OBJ_FRAME,x
    sec
    sbc #$41
    asl a
    tay
    lda PacingDiver0EBEBoxes,y
    sta OBJ_HITBOX_DX,x
    lda PacingDiver0EBEBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda #$04
    sta OBJ_HITBOX_HALF_W,x
    lda #$0F
    sta OBJ_HITBOX_HALF_H,x
    lda OBJ_START_ARG,x
    beq :+
    jmp @at3
:
    CALL LevelXBefore150_0EBE
    bcs @at4
    CALL VecDistanceXToPlayer
    cmp #$30
    bcc :+
    jmp @at3
:
    CALL VecNextRandom
    bcc :+
    jmp @at3
:
@at4:
    lda OBJ_FRAME,x
    sec
    sbc #$41
    tay
    lda PacingDiver0EBEDives,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    lda #$20
    sta OBJ_VY+1,y
    lda OBJ_FACING_LEFT,x
    beq @at5
    CALL VecNegateVelocityX
@at5:
    CALL VecApplyVelocity
    stz OBJ_HITBOX_DX,x
    stz OBJ_HITBOX_DY,x
    lda #$08
    sta OBJ_HITBOX_HALF_W,x
    lda #$12
    sta OBJ_HITBOX_HALF_H,x
    lda #$22
    sta OBJ_FRAME,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VX,x
    stz OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_SUBSTATE,x
@at3:
    rts

; @original AppearThenWalk0EBF 71:D7BE
; WHAT IT DOES: Stands (cleared when far off screen), then walks until OBJ_WORK_E and turns to the player with the state on.
; HOW: The calls in turn.
; PORT: the slot's words with the slot doubled in X or Y; routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object, Y (it reaches the terrain probe). Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes List_0EBF_D81A 71:D81A 9
AppearThenWalk0EBF:
.a8
.i8
    lda OBJ_SUBSTATE,x
    beq :+
    jmp @at0
:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$20
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
    txa
    asl a
    tay
    lda OBJ_X+1,y
    beq @at1
    bmi @at2
    lda OBJ_X,y
    cmp #$40
    bcc @at3
    JUMP VecClearObject
@at3:
    rts
@at2:
    lda OBJ_X,y
    cmp #$C0
    bcs @at1
    JUMP VecClearObject
@at1:
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(List_0EBF_D81A)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @at4
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at4:
    JUMP StopAtWall0EC0

; @original NextSectionByRoute10BD 6B:8513
; WHAT IT DOES: Moves to the next section or stage by the route in zField8C, with its sound or cry, and restarts the sub-mode.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses; HuC6280-only instructions from huc.inc.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: nothing (X reaches the calls). Exit: no caller reads a register after it.
; @disc load scene 5 0 67 69
; @disc bytes SectionStepByRoute10BD 6B:843C 4
NextSectionByRoute10BD:
.a8
.i8
    lda <zField8C
    dec a
    and #$01
    tay
    rep #$20
    .a16
    lda SectionStepByRoute10BD,y
    and #$00FF
    xba
    sta ScrollStepX
    sep #$20
    .a8
    lda OBJ_X+0
    clc
    adc SectionStepByRoute10BD+2,y
    sta OBJ_X+0
    CALL MapThenFadeB10BD
    CALL StepScrollAndRunObjects
    lda ScrollX
    beq @at0
    rts
@at0:
    lda <zField8C
    cmp #$07
    bcs @at1
    CALL StageSectionNext10BD
    sta <zField86
    bra @at2
@at1:
    inc <zField83
    lda <zStage
    cmp #$83
    beq @at2
    cmp #$89
    beq @at2
    cmp #$0C
    beq @at3
    cmp #$8C
    beq @at4
    cmp #$8E
    beq @at2
    SMB_KEEP 4, <zField8E
    lda #$FE
    CALL VecSoundCommand
    bra @at2
@at3:
    lda <zField92
    cmp #$04
    beq @at4
    lda #$1C
    clc
    adc <zCharacter
    CALL VecAdpcmLoad
@at4:
    lda #$5B
    sta <zFadeSound
    CALL VecSoundCommand
@at2:
    SMB_KEEP 1, <zField8E
    lda <zField8C
    cmp #$07
    bcs @at5
    CALL StartStageListsR
@at5:
    CALL ExpandStageVramRunsR
    jsr ClearScrollStateBlocksB49   ; the original's two TAI block fills from KernelZeros
    lda <zField8E
    pha
    CALL LoadStageEntryR
    pla
    sta <zField8E
    lda <zRasterEffect
    cmp #$0E
    beq @at6
    cmp #$0F
    bne @at7
@at6:
    CALL SetUpScroll10BD
    bra @at8
@at7:
    lda CameraMode
    cmp #$0D
    beq @at9
    cmp #$11
    bne @at8
@at9:
    CALL MapOverlayBank7
    CALL StageSetUpScroll10C5
    CALL LoadStageEntryR
@at8:
    RMB_KEEP 1, <zField8E
    lda <zField8C
    cmp #$09
    bcs @at10
    cmp #$07
    bcs @at11
@at10:
    CALL SetUpStageObjectsR
@at11:
    stz <zField8C
    stz <zPaused
    lda #$01
    sta <zGameSubMode
    rts

; @original HomeOnPointSpawning10CB 70:B4B3
; WHAT IT DOES: Flies turning toward a point chosen at random now and then, spawning; a hit of 5 steps the state.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 67 69
; @disc bytes HomeOnPointSpawning10CBPoints 70:B58B 32
; @disc load scene 5 0 67 69
; @disc bytes List_10CB_B580 70:B580 11
HomeOnPointSpawning10CB:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_10CB_B580)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at0:
    CALL SpawnInFreeSlotEvery30
    lda OBJ_WORK_K,x
    bne @at1
    CALL VecNextRandom
    and #$3F
    clc
    adc #$30
    sta OBJ_WORK_K,x
    CALL VecNextRandom
    and #$07
    sta OBJ_WORK_J,x
@at1:
    dec OBJ_WORK_K,x
    lda OBJ_WORK_I,x
    sta <zTemp00
    lda OBJ_WORK_H,x
    sta <zTemp01
    lda OBJ_WORK_G,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_J,x
    asl a
    asl a
    tay
    rep #$20
    .a16
    lda HomeOnPointSpawning10CBPoints,y
    sta <zTemp08
    lda HomeOnPointSpawning10CBPoints+2,y
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    sta <zTemp02
    lda #$04
    sta <zTemp00
    lda OBJ_WORK_G,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FC
    sta OBJ_WORK_G,x
    sec
    sbc <zTemp02
    clc
    adc #$04
    cmp #$08
    bcs @at2
    lda OBJ_WORK_H,x
    cmp #$02
    bcc @at3
    lda OBJ_WORK_I,x
    cmp #$40
    bcc @at3
    lda #$02
    sta OBJ_WORK_H,x
    lda #$40
    sta OBJ_WORK_I,x
    rts
@at3:
    lda OBJ_WORK_I,x
    clc
    adc #$10
    sta OBJ_WORK_I,x
    lda OBJ_WORK_H,x
    adc #$00
    sta OBJ_WORK_H,x
@at5:
    rts
@at2:
    lda OBJ_WORK_H,x
    bne @at4
    lda OBJ_WORK_I,x
    cmp #$E0
    bcc @at5
@at4:
    lda OBJ_WORK_I,x
    sec
    sbc #$10
    sta OBJ_WORK_I,x
    lda OBJ_WORK_H,x
    sbc #$00
    sta OBJ_WORK_H,x
    rts

; WHAT IT DOES: The original's two block fills from KernelZeros (TAI), which keep A, X, Y and the flags: the 48 bytes
; from ScrollXFrac (ScrollXFrac, ScrollX, ScrollYFrac, ScrollY), and the 136 bytes from ScrollColumnBlocks.
; HOW: The first run is contiguous in this port's memory. The second is spread: every variable of asm/rondo/include/ram.inc with an
; address from $3E66 to $3EED is cleared by name (the same set as snes/game/stage0608_entries_c.s's ClearScrollStateBlocks0A8E).
; Entry: nothing. Exit: A, X, Y and the flags as they were.
ClearScrollStateBlocksB49:
.a8
.i8
    php
    pha
    phx
    ldx #$2F
@scroll:
    stz ScrollXFrac,x
    dex
    bpl @scroll
    CLEAR_ORIG_3E66_136
    plx
    pla
    plp
    rts

; @original SetUpScroll10BD 6B:88FB
; WHAT IT DOES: Keeps the camera's X (ScrollXHiScreen and ScrollX) in zBiosAl-Ah, clears the scroll state and the column blocks, loads the section's
; entry (zField8E kept), maps overlay bank 7 and runs the program's StageSetUpScroll; when the table gives 1 for zRasterEffect, clears and loads again
; and runs StageSetUpScrollByEffect; then clears once more and falls into LoadStageEntryR. The bytes of SetUpStageScrollTwice116E with this program's
; calls ($ACDC, $AD41 of the program at 10C5; the entry load at $8952).
; HOW: ClearScrollStateBlocksB49 for the TAI block clears; the entry load between a PHA and PLA of zField8E; the table read by zRasterEffect.
; Entry: X and Y as the block moves push them. Exit: as LoadStageEntryR.
; @disc load scene 5 0 67 69
; @disc bytes SetUpScroll10BDEffects 6B:88CE 30
SetUpScroll10BD:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    jsr ClearScrollStateBlocksB49
    lda <zField8E
    pha
    CALL LoadStageEntryR
    pla
    sta <zField8E
    CALL MapOverlayBank7
    CALL StageSetUpScroll10C5
    ldy <zRasterEffect
    lda SetUpScroll10BDEffects,y
    beq @at0
    jsr ClearScrollStateBlocksB49
    lda <zField8E
    pha
    CALL LoadStageEntryR
    pla
    sta <zField8E
    CALL StageSetUpScrollByEffect10C5
@at0:
    jsr ClearScrollStateBlocksB49
    JUMP LoadStageEntryR    ; the original falls into it
