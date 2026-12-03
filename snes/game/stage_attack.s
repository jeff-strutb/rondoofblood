; A stage's attack and door routines: asm/rondo/object/stage_attack.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; StageClearVramRowsOn only writes the video chip and is not converted (hw/stage_attack.txt). The stage hit report's shared
; tail is HitReportHandler (hit_test.s): its rts, which StageHitReportLow branches to, is the rts after the CALL here.

.p816
.include "state.inc"
.include "huc.inc"

.export StageHitReportLow, StageHitReportHigh, StageHitReportTop, StageDoorTouched

.segment "CODE"
.a8
.i8

; (not converted, hardware) @original StageClearVramRowsOn 6B:9364
; WHAT IT DOES: Writes rows of $40 zero words to the VDC from where it points, zTemp00 rows.
; HOW: ST1 and ST2 of zero, DEC zTemp00 until it is zero (a count of 0 writes 256 rows).
; Entry: zTemp00 rows, the VDC's write address set. Exit: X 0, N 0, Z 1. A, Y, C and V kept.


; @original StageHitReportLow 6B:955B
; WHAT IT DOES: Records an attack's hit: the side from OBJ_PACE bit 0 into the attack's report byte; unless it is 2,
; the hit report kept and the attack's power taken as the object's hit.
; HOW: AND, INC; the shared end at $9564.
; Entry: X the object, Y the attack. Exit: side 2: A 2, Z 1, C 1; else A the power, N and Z from it. X, Y, V kept.
StageHitReportLow:
.a8
.i8
    lda OBJ_PACE,x
    and #$01
    inc a
    sta OBJ_ATTACK_SIDE,y
StageHitReportLow_at0:
    cmp #$02
    beq StageHitReportLow_ret
    CALL HitReportHandler
StageHitReportLow_ret:
    rts

; @original StageHitReportHigh 6B:9587
; WHAT IT DOES: As StageHitReportLow with the side from OBJ_PACE bit 1.
; HOW: AND, LSR, INC; BRA to $9564.
; Entry, exit: as StageHitReportLow.
StageHitReportHigh:
.a8
.i8
    lda OBJ_PACE,x
    and #$02
    lsr a
    inc a
    sta OBJ_ATTACK_SIDE,y
    bra StageHitReportLow_at0

; @original StageHitReportTop 6B:9593
; WHAT IT DOES: As StageHitReportLow with the side from OBJ_PACE bit 7; side 2 gives the attack power 5 and is
; reported all the same.
; HOW: AND, two ROLs and AND (bit 7 to bit 0), INC; the report from $9568.
; Entry: X the object, Y the attack. Exit: A the power, N and Z from it; C 0, or 1 when side 2. X, Y, V kept.
StageHitReportTop:
.a8
.i8
    lda OBJ_PACE,x
    and #$80
    rol a
    rol a
    and #$01
    inc a
    sta OBJ_ATTACK_SIDE,y
    cmp #$02
    bne StageHitReportTop_report
    lda #$05
    sta OBJ_ATTACK_POWER,y
    bra StageHitReportTop_report
StageHitReportTop_report:
    CALL HitReportHandler
    rts

; @original StageDoorTouched 6B:99EF
; WHAT IT DOES: A door the player can go through: while he is ready for it and the door is not held, a hit of 1 or 2
; takes him: the door's argument gives zField8C, the camera modes 1 and $18 reset, sub-step 3, the door's opening
; started; an argument with a high nibble also stops the raster effect and, but for $F0, starts a list on channel 6;
; one with a zero high nibble and 2 to 5 fades the CD.
; HOW: StageDoorHeld EOR 1 AND PlayerDoorReady; CPs of OBJ_HIT_TAKEN and OBJ_START_ARG; StartListChannelKind2 with X
; kept; the tail JMP to cd_fade.
; Entry: X object. Exit: as the path it took leaves them, X kept.
StageDoorTouched:
.a8
.i8
    lda StageDoorHeld
    eor #$01
    and PlayerDoorReady
    beq StageDoorTouched_at0
    lda OBJ_HIT_TAKEN,x
    beq StageDoorTouched_at0
    cmp #$03
    bcs StageDoorTouched_at0
    lda OBJ_START_ARG,x
    and #$0F
    inc a
    sta <zField8C
    lda CameraMode
    cmp #$01
    beq StageDoorTouched_at1
    cmp #$18
    bne StageDoorTouched_at2
StageDoorTouched_at1:
    stz CameraMode
StageDoorTouched_at2:
    lda #$03
    sta <zSubStep
    inc OBJ_STATE,x
    stz OBJ_GATE_STEP,x
    lda #$04
    sta OBJ_GATE_WAIT,x
    lda OBJ_START_ARG,x
    and #$F0
    beq StageDoorTouched_at3
    stz <zRasterEffect
    stz CameraMode
    cmp #$F0
    beq StageDoorTouched_at0
    lsr a
    lsr a
    lsr a
    lsr a
    ora #$80
    phx
    ldx #$06
    CALL VecStartListChannelKind2
    plx
StageDoorTouched_at0:
    rts
StageDoorTouched_at3:
    lda OBJ_START_ARG,x
    cmp #$02
    bcc StageDoorTouched_at0
    cmp #$06
    bcs StageDoorTouched_at0
    lda #$0C
    JUMP BiosCdFade


