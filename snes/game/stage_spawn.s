; asm/rondo/system/stage_spawn.s converted for the SA-1 (the routines Stage 0 runs). Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export SpawnStageObjectsRows34, SpawnStageObjectsRows01, SpawnStageObjectsRows01Long, SpawnStageObjectsRows34Long
.import SpawnStageObject

.segment "CODE"
.a8
.i8

; @original SpawnStageObjectsRows34 6B:8F98
; WHAT IT DOES: Unless zField8E bit 0 is set, puts the stage's spawn rows 3 and 4 in their
; slots and sets the two objects up: their high position bytes back one, speed 4, hold $20,
; the player byte 2, and the first one's angle cleared.
; HOW: SpawnStageObject for row 3 and row 4, then the stores.
; Eleven stage overlays hold this code, the ones whose spawn code is at $93B0.
; Entry: nothing. Exit: A 2, X 4, Y the second row's slot, N 0, Z 0, C and V as the spawn left
; them; with bit 0 set everything is kept.
SpawnStageObjectsRows34:
.a8
.i8
    BBR_KEEP 0, <zField8E, SpawnStageObjectsRows34_at0
    rts
SpawnStageObjectsRows34_at0:
    ldx #$03
    CALL SpawnStageObject
    inx
    CALL SpawnStageObject
    dec OBJ_X+169
    dec OBJ_Y+171
    lda #$04
    sta OBJ_VX+169
    sta OBJ_VY+171
    lda #$20
    sta OBJ_WORK_E+84
    sta OBJ_WORK_E+85
    lda #$02
    sta TimeSlowMode
    stz OBJ_WORK_G+84
    rts

; @original SpawnStageObjectsRows01 6B:8B53
; WHAT IT DOES: Puts the stage's first two spawn rows in their slots, clears two stage state
; bytes (one to $C0), clears bit 5 of zField8E and starts list channel 2 with list $65.
; HOW: SpawnStageObject for row 0 and row 1, then the stores, then StartListChannelKind2.
; Eleven stage overlays hold this code, the ones whose spawn code is at $93B0.
; Entry: nothing. Exit: A 2, X 2, Y the second row's slot, N 0, Z 0. C and V as the spawn left them.
SpawnStageObjectsRows01:
.a8
.i8
    CLX_KEEP
    CALL SpawnStageObject
    inx
    CALL SpawnStageObject
    stz StageShownStock
    lda #$C0
    sta StageShownStock+1
    RMB_KEEP 5, <zField8E
    lda #$65
    ldx #$02
    JUMP VecStartListChannelKind2

; @original SpawnStageObjectsRows01Long 6B:8B53
; WHAT IT DOES: SpawnStageObjectsRows01 for the other stage group, whose spawn code is at $96C2.
; HOW: The same code, calling SpawnStageObjectLong.
; Entry, exit: as SpawnStageObjectsRows01.
SpawnStageObjectsRows01Long:
.a8
.i8
    CLX_KEEP
    CALL SpawnStageObjectLong
    inx
    CALL SpawnStageObjectLong
    stz StageShownStock
    lda #$C0
    sta StageSequenceDelay
    RMB_KEEP 5, <zField8E
    lda #$65
    ldx #$02
    JUMP VecStartListChannelKind2

; @original SpawnStageObjectsRows34Long 6B:8F98
; WHAT IT DOES: SpawnStageObjectsRows34 for the other stage group, whose spawn code is at $96C2.
; HOW: The same code, calling SpawnStageObjectLong.
; Entry, exit: as SpawnStageObjectsRows34.
SpawnStageObjectsRows34Long:
.a8
.i8
    BBR_KEEP 0, <zField8E, SpawnStageObjectsRows34Long_at0
    rts
SpawnStageObjectsRows34Long_at0:
    ldx #$03
    CALL SpawnStageObjectLong
    inx
    CALL SpawnStageObjectLong
    dec OBJ_X+169
    dec OBJ_Y+171
    lda #$04
    sta OBJ_VX+169
    sta OBJ_VY+171
    lda #$20
    sta OBJ_WORK_E+84
    sta OBJ_WORK_E+85
    lda #$02
    sta TimeSlowMode
    stz OBJ_WORK_G+84
    rts
