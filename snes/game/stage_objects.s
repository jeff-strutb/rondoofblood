; asm/rondo/system/stage_objects.s converted for the SA-1: SetUpStageObjects in each of the 23 stage overlays (the same code; each
; overlay's section records are its own, read from the disc at build time). Conventions: snes/game/player_input.s's head;
; snes/game/CONVENTIONS.md.
;
; A section's record is four bytes: the object stream's place (a word), the axis, the clear-the-flags byte. The place is
; the original's address of the stream in the object bank (bank 6F and up at $A000), copied as the original has it into
; LevelStream: the stream's data is in no converted file yet, so the word is not a native address and LevelStreamBank is
; not set here (a pointer that must reach another file's data: undecided, reported).
; The two pairs of banks the original maps (the object loop's, then the stream's: an offset byte the overlay keeps) are the
; hardware's bank mapping (snes/game/hw/stage_objects.txt): none is written.

.p816
.include "state.inc"

.export SetUpStageObjects024D, SetUpStageObjectsB, SetUpStageObjectsC, SetUpStageObjectsD, SetUpStageObjectsE, SetUpStageObjectsF, SetUpStageObjectsG, SetUpStageObjectsH, SetUpStageObjectsI, SetUpStageObjectsJ, SetUpStageObjectsK, SetUpStageObjectsL, SetUpStageObjectsM, SetUpStageObjectsN, SetUpStageObjectsO, SetUpStageObjectsP, SetUpStageObjectsQ, SetUpStageObjectsR, SetUpStageObjectsS, SetUpStageObjectsT, SetUpStageObjectsU, SetUpStageObjectsV, SetUpStageObjectsW

.segment "CODE"
.a8
.i8

; @original SetUpStageObjects 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjects024D:              ; Stage 0's program (024D); SetUpStageObjects chooses the loaded program's copy (stage_program_dispatch.s)
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecords,y
    sta LevelStreamLo
    lda StageObjectRecords+1,y
    sta LevelStreamHi
    lda StageObjectRecords+2,y
    sta LevelAxis
    lda StageObjectRecords+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsB 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9D01.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsB:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsB,y
    sta LevelStreamLo
    lda StageObjectRecordsB+1,y
    sta LevelStreamHi
    lda StageObjectRecordsB+2,y
    sta LevelAxis
    lda StageObjectRecordsB+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsC 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9EBD.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsC:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsC,y
    sta LevelStreamLo
    lda StageObjectRecordsC+1,y
    sta LevelStreamHi
    lda StageObjectRecordsC+2,y
    sta LevelAxis
    lda StageObjectRecordsC+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsD 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9F90.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsD:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsD,y
    sta LevelStreamLo
    lda StageObjectRecordsD+1,y
    sta LevelStreamHi
    lda StageObjectRecordsD+2,y
    sta LevelAxis
    lda StageObjectRecordsD+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsE 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9E19.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsE:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsE,y
    sta LevelStreamLo
    lda StageObjectRecordsE+1,y
    sta LevelStreamHi
    lda StageObjectRecordsE+2,y
    sta LevelAxis
    lda StageObjectRecordsE+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsF 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9E90.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsF:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsF,y
    sta LevelStreamLo
    lda StageObjectRecordsF+1,y
    sta LevelStreamHi
    lda StageObjectRecordsF+2,y
    sta LevelAxis
    lda StageObjectRecordsF+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsG 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9E00.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsG:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsG,y
    sta LevelStreamLo
    lda StageObjectRecordsG+1,y
    sta LevelStreamHi
    lda StageObjectRecordsG+2,y
    sta LevelAxis
    lda StageObjectRecordsG+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsH 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9ED6.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsH:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsH,y
    sta LevelStreamLo
    lda StageObjectRecordsH+1,y
    sta LevelStreamHi
    lda StageObjectRecordsH+2,y
    sta LevelAxis
    lda StageObjectRecordsH+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsI 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9E30.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsI:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsI,y
    sta LevelStreamLo
    lda StageObjectRecordsI+1,y
    sta LevelStreamHi
    lda StageObjectRecordsI+2,y
    sta LevelAxis
    lda StageObjectRecordsI+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsJ 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9EA1.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsJ:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsJ,y
    sta LevelStreamLo
    lda StageObjectRecordsJ+1,y
    sta LevelStreamHi
    lda StageObjectRecordsJ+2,y
    sta LevelAxis
    lda StageObjectRecordsJ+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsK 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9E05.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsK:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsK,y
    sta LevelStreamLo
    lda StageObjectRecordsK+1,y
    sta LevelStreamHi
    lda StageObjectRecordsK+2,y
    sta LevelAxis
    lda StageObjectRecordsK+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsL 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9EA4.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsL:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsL,y
    sta LevelStreamLo
    lda StageObjectRecordsL+1,y
    sta LevelStreamHi
    lda StageObjectRecordsL+2,y
    sta LevelAxis
    lda StageObjectRecordsL+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsM 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9EA1.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsM:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsM,y
    sta LevelStreamLo
    lda StageObjectRecordsM+1,y
    sta LevelStreamHi
    lda StageObjectRecordsM+2,y
    sta LevelAxis
    lda StageObjectRecordsM+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsN 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9ED3.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsN:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsN,y
    sta LevelStreamLo
    lda StageObjectRecordsN+1,y
    sta LevelStreamHi
    lda StageObjectRecordsN+2,y
    sta LevelAxis
    lda StageObjectRecordsN+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsO 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9F36.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsO:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsO,y
    sta LevelStreamLo
    lda StageObjectRecordsO+1,y
    sta LevelStreamHi
    lda StageObjectRecordsO+2,y
    sta LevelAxis
    lda StageObjectRecordsO+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsP 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9F47.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsP:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsP,y
    sta LevelStreamLo
    lda StageObjectRecordsP+1,y
    sta LevelStreamHi
    lda StageObjectRecordsP+2,y
    sta LevelAxis
    lda StageObjectRecordsP+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsQ 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9D8A.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsQ:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsQ,y
    sta LevelStreamLo
    lda StageObjectRecordsQ+1,y
    sta LevelStreamHi
    lda StageObjectRecordsQ+2,y
    sta LevelAxis
    lda StageObjectRecordsQ+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsR 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9F4A.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsR:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsR,y
    sta LevelStreamLo
    lda StageObjectRecordsR+1,y
    sta LevelStreamHi
    lda StageObjectRecordsR+2,y
    sta LevelAxis
    lda StageObjectRecordsR+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsS 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9D54.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsS:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsS,y
    sta LevelStreamLo
    lda StageObjectRecordsS+1,y
    sta LevelStreamHi
    lda StageObjectRecordsS+2,y
    sta LevelAxis
    lda StageObjectRecordsS+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsT 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9F7E.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsT:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsT,y
    sta LevelStreamLo
    lda StageObjectRecordsT+1,y
    sta LevelStreamHi
    lda StageObjectRecordsT+2,y
    sta LevelAxis
    lda StageObjectRecordsT+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsU 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9E26.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsU:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsU,y
    sta LevelStreamLo
    lda StageObjectRecordsU+1,y
    sta LevelStreamHi
    lda StageObjectRecordsU+2,y
    sta LevelAxis
    lda StageObjectRecordsU+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsV 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9F6D.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsV:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsV,y
    sta LevelStreamLo
    lda StageObjectRecordsV+1,y
    sta LevelStreamHi
    lda StageObjectRecordsV+2,y
    sta LevelAxis
    lda StageObjectRecordsV+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; @original SetUpStageObjectsW 6B:8A5F
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and
; the axis from the section's record, clears the event flags when the record says to, maps the
; object banks, walks the whole stream once, and runs the first frame of objects.
; HOW: A four-byte record per zField83 gives the stream's position (two bytes), the axis and a
; clear-the-flags byte. The original's two bank pairs are not mapped (hardware); StreamFullWalk
; then walks the stream from the scroll, and StepScrollAndRunObjects ends it.
; The same code as SetUpStageObjects; this overlay's section records are the disc's at $9F31.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjectsW:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    lda <zField83
    asl a
    asl a
    tay
    lda StageObjectRecordsW,y
    sta LevelStreamLo
    lda StageObjectRecordsW+1,y
    sta LevelStreamHi
    lda StageObjectRecordsW+2,y
    sta LevelAxis
    lda StageObjectRecordsW+3,y
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; The overlays' section records, from the disc: 16 records of four bytes (the sections the game numbers).
; @disc load stage 0
; @disc bytes StageObjectRecords 6B:9BD2 64
; @disc load stage 2
; @disc bytes StageObjectRecordsB 6B:9D01 64
; @disc load stage 19
; @disc bytes StageObjectRecordsC 6B:9EBD 64
; @disc load stage 20
; @disc bytes StageObjectRecordsD 6B:9F90 64
; @disc load stage 4
; @disc bytes StageObjectRecordsE 6B:9E19 64
; @disc load stage 21
; @disc bytes StageObjectRecordsF 6B:9E90 64
; @disc load stage 5
; @disc bytes StageObjectRecordsG 6B:9E00 64
; @disc load stage 22
; @disc bytes StageObjectRecordsH 6B:9ED6 64
; @disc load stage 6
; @disc bytes StageObjectRecordsI 6B:9E30 64
; @disc load stage 23
; @disc bytes StageObjectRecordsJ 6B:9EA1 64
; @disc load stage 7
; @disc bytes StageObjectRecordsK 6B:9E05 64
; @disc load stage 24
; @disc bytes StageObjectRecordsL 6B:9EA4 64
; @disc load stage 8
; @disc bytes StageObjectRecordsM 6B:9EA1 64
; @disc load stage 25
; @disc bytes StageObjectRecordsN 6B:9ED3 64
; @disc load stage 9
; @disc bytes StageObjectRecordsO 6B:9F36 64
; @disc load stage 26
; @disc bytes StageObjectRecordsP 6B:9F47 64
; @disc load stage 10
; @disc bytes StageObjectRecordsQ 6B:9D8A 64
; @disc load stage 27
; @disc bytes StageObjectRecordsR 6B:9F4A 64
; @disc load stage 11
; @disc bytes StageObjectRecordsS 6B:9D54 64
; @disc load stage 12
; @disc bytes StageObjectRecordsT 6B:9F7E 64
; @disc load stage 14
; @disc bytes StageObjectRecordsU 6B:9E26 64
; @disc load stage 31
; @disc bytes StageObjectRecordsV 6B:9F6D 64
; @disc load stage 16
; @disc bytes StageObjectRecordsW 6B:9F31 64
