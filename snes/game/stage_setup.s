; asm/rondo/system/stage_setup.s converted for the SA-1 (the routines Stage 0 runs). Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export ClearStageStateBytes, SpawnStageObject, SpawnStageObjectLong
.import VecClearObjectInY

.import StageSpawnSlot, StageSpawnFrame, StageSpawnKind, StageSpawnXLo, StageSpawnYLo

.segment "CODE"
.a8
.i8

; @original ClearStageStateBytes 6B:919F
; WHAT IT DOES: Zeroes four of the stage's state bytes, the ones a stage restart or its
; start-of-stage handler clears together.
; HOW: Four stores of zero, into the stage overlay's state bytes (StageVar350E, StageVar3566,
; StageVar35BE and the blend step).
; Entry: nothing. Exit: A, X, Y and flags kept.
ClearStageStateBytes:
    .a8
    .i8
    stz OBJ_WORK_D+86
    stz OBJ_WORK_E+86
    stz OBJ_WORK_F+86
    stz OBJ_WORK_I+86
    rts

; @original SpawnStageObject 6B:93B0
; WHAT IT DOES: Puts a new object in the slot a row of the stage's spawn tables names: the
; slot is emptied, then given the row's frame, kind and X and Y low bytes.
; HOW: OBJ_X and OBJ_Y are written as bytes (the original stores only the low bytes, OBJ_X_LO/OBJ_Y_LO, into the word's low byte; no carry reaches the high byte). The five tables are read by the row, X; the slot comes from the first. The other stage
; group's copy, SpawnStageObjectLong, reads its own tables.
; Entry: X the row, 0 to 7. Exit: A the Y low byte given, N and Z from it, Y the slot, X kept.
SpawnStageObject:
    .a8
    .i8
    lda StageSpawnSlot,x
    tay
    CALL VecClearObjectInY
    lda StageSpawnFrame,x
    sta OBJ_FRAME,y
    lda StageSpawnKind,x
    sta OBJ_SPRITE_SET,y
    php                         ; the call's flags: C and V are the exit's
    phy
    tya
    asl a                       ; the slot doubled, for the position's words
    tay
    lda StageSpawnXLo,x
    sta OBJ_X,y
    lda StageSpawnYLo,x
    sta OBJ_Y,y
    ply
    plp
    ora #$00                    ; N and Z from the Y low byte again (the pulls took them)
    rts

; The other stage group's spawn tables (05BF's group: the overlay of the scene 24 here), read from the disc by the build.
; @disc load scene 24
; @disc bytes StageSpawnSlotB 6B:96E2 8
; @disc bytes StageSpawnFrameB 6B:96EA 8
; @disc bytes StageSpawnKindB 6B:96F2 8
; @disc bytes StageSpawnXLoB 6B:96FA 8
; @disc bytes StageSpawnYLoB 6B:9702 8

; @original SpawnStageObjectLong 6B:96C2
; WHAT IT DOES: SpawnStageObject for the other stage group, which keeps its spawn tables at
; $96E2 to $9702.
; HOW: The same code as SpawnStageObject with its own tables (SpawnStageObject's conversion).
; Entry: X the row, 0 to 7. Exit: as SpawnStageObject.
SpawnStageObjectLong:
    .a8
    .i8
    lda StageSpawnSlotB,x
    tay
    CALL VecClearObjectInY
    lda StageSpawnFrameB,x
    sta OBJ_FRAME,y
    lda StageSpawnKindB,x
    sta OBJ_SPRITE_SET,y
    php                         ; the call's flags: C and V are the exit's
    phy
    tya
    asl a                       ; the slot doubled, for the position's words
    tay
    lda StageSpawnXLoB,x
    sta OBJ_X,y
    lda StageSpawnYLoB,x
    sta OBJ_Y,y
    ply
    plp
    ora #$00                    ; N and Z from the Y low byte again (the pulls took them)
    rts
